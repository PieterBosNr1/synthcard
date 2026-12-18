// Implementations for the host stand-ins, plus stand-ins for the storage layer
// (SD / NVS) so the UI can be driven without a card.
#include <M5Cardputer.h>
#include "storage/storage.h"
#include "ui/ui.h"
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

M5Stub  M5;
EspStub ESP;
CardputerStub M5Cardputer;

namespace fonts { const lgfx::IFont Font0{0}, Font2{2}, Font4{4}; }

static uint32_t g_ms = 0;
uint32_t millis() { return g_ms += 7; }
uint32_t micros() { return g_ms * 1000; }
void delay(uint32_t) {}
namespace synth { void uiServiceScreenshot() {} }  // no serial on the host
uint32_t esp_random() { static uint32_t s = 12345; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }

// Walking the string is the whole point: a bad const char* faults here under
// ASan instead of silently rendering garbage (or rebooting) on the device.
// The backtrace is only available in the sanitised build; the same file also
// links into the plain tools.
#if defined(__SANITIZE_ADDRESS__)
extern "C" void __sanitizer_print_stack_trace(void);
#else
static void __sanitizer_print_stack_trace(void) {}
#endif
void hostCheckString(const char* s) {
    if (!s) {
        fprintf(stderr, "FATAL: null string passed to the display\n");
        __sanitizer_print_stack_trace();
        abort();
    }
    volatile size_t n = strlen(s);
    (void)n;
}

// --- text layout check ------------------------------------------------------
namespace {
struct TextBox { int x0, y0, x1, y1; char s[48]; };
TextBox g_boxes[128];
int g_boxCount = 0, g_frameW = 240, g_frameH = 135;
}
// Each distinct problem once, in the order found: the same frame is drawn many
// times over, and one bad layout should read as one line, not thousands.
static std::set<std::string> g_seen;
static std::vector<std::string> g_problems;
int textProblemCount() { return (int)g_problems.size(); }
const char* textProblem(int i) { return g_problems[i].c_str(); }

static void textProblem(const char* fmt, const char* a, const char* b) {
    char msg[160];
    snprintf(msg, sizeof(msg), fmt, a, b);
    if (g_seen.insert(msg).second) g_problems.push_back(msg);
}

void hostFrameStart(int w, int h) { g_boxCount = 0; g_frameW = w; g_frameH = h; }

void hostFill(int x, int y, int w, int h) {
    int k = 0;
    for (int i = 0; i < g_boxCount; ++i) {
        const TextBox& b = g_boxes[i];
        const bool covered = b.x0 < x + w && x < b.x1 && b.y0 < y + h && y < b.y1;
        if (!covered) g_boxes[k++] = b;
    }
    g_boxCount = k;
}

void hostText(int fontId, uint8_t datum, const char* s, int x, int y) {
    if (fontId != 0 || !s || !*s) return;          // only Font0 has a known width
    const int w = 6 * (int)strlen(s) - 1;          // the last column is spacing
    int x0 = x;
    if (datum == top_center) x0 = x - (w + 1) / 2;
    if (datum == top_right)  x0 = x - w;
    TextBox nb{x0, y, x0 + w, y + 8, {0}};
    snprintf(nb.s, sizeof(nb.s), "%s", s);
    if (nb.x0 < 0 || nb.x1 > g_frameW) textProblem("'%s' runs off the screen%s", nb.s, "");
    // Side by side on one line, two strings need a visible gap, or they read
    // as one word: the glyphs' own spacing is 1 px, so ask for 4.
    constexpr int kGap = 4;
    for (int i = 0; i < g_boxCount; ++i) {
        const TextBox& b = g_boxes[i];
        if (nb.x0 < b.x1 + kGap && b.x0 < nb.x1 + kGap && nb.y0 < b.y1 && b.y0 < nb.y1)
            textProblem("'%s' overlaps or touches '%s'", nb.s, b.s);
    }
    if (g_boxCount < 128) g_boxes[g_boxCount++] = nb;
}

const KeyValue_t _key_value_map[4][14] = {
    {{'`','~'},{'1','!'},{'2','@'},{'3','#'},{'4','$'},{'5','%'},{'6','^'},{'7','&'},
     {'8','*'},{'9','('},{'0',')'},{'-','_'},{'=','+'},{KEY_BACKSPACE,KEY_BACKSPACE}},
    {{KEY_TAB,KEY_TAB},{'q','Q'},{'w','W'},{'e','E'},{'r','R'},{'t','T'},{'y','Y'},{'u','U'},
     {'i','I'},{'o','O'},{'p','P'},{'[','{'},{']','}'},{'\\','|'}},
    {{KEY_FN,KEY_FN},{KEY_LEFT_SHIFT,KEY_LEFT_SHIFT},{'a','A'},{'s','S'},{'d','D'},{'f','F'},
     {'g','G'},{'h','H'},{'j','J'},{'k','K'},{'l','L'},{';',':'},{'\'','"'},{KEY_ENTER,KEY_ENTER}},
    {{KEY_LEFT_CTRL,KEY_LEFT_CTRL},{KEY_OPT,KEY_OPT},{KEY_LEFT_ALT,KEY_LEFT_ALT},{'z','Z'},
     {'x','X'},{'c','C'},{'v','V'},{'b','B'},{'n','N'},{'m','M'},{',','<'},{'.','>'},
     {'/','?'},{' ',' '}},
};

// --- storage stand-ins ------------------------------------------------------
namespace synth {
void settingsLoad(Settings&) {}
void settingsSave(const Settings&) {}
bool sdAvailable() { return false; }
bool projectSave(const Project&, const char*, void*, char* err, int n) { snprintf(err, n, "No SD card."); return false; }
bool projectLoad(Project&, const char*, void*, char* err, int n) { snprintf(err, n, "No SD card."); return false; }
bool projectDelete(const char*, char* err, int n) { snprintf(err, n, "No SD card."); return false; }
int  projectList(char out[][kNameLen], int maxCount) {
    // Pretend a card with a few projects so the FILE browser is exercised.
    const char* names[] = {"DEMO", "ACIDJAM", "A_VERY_LONG_NAME"};
    int n = 0;
    for (; n < 3 && n < maxCount; ++n) { strncpy(out[n], names[n], kNameLen - 1); out[n][kNameLen - 1] = 0; }
    return n;
}
}  // namespace synth

// Every colour the UI hands to the canvas passes through here. In palette mode
// the whole interface has to live inside the sixteen entries; anything else is
// a colour that would silently render as the nearest match on the device. This
// is what makes the 4-bit canvas provable rather than merely plausible.
int g_colorViolations = 0;
uint32_t g_worstColor = 0;

void hostCheckColor(uint32_t c) {
#if SC_CANVAS_4BIT
    if (c >= (uint32_t)synth::ui::kPaletteSize) {
        ++g_colorViolations;
        if (c > g_worstColor) g_worstColor = c;
    }
#else
    (void)c;
#endif
}
