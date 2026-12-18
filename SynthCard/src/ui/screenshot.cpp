// Remote control over USB serial, for looking at and driving the device
// without it in hand. One command per line:
//   SHOT        reply with the canvas as it was last pushed (layout below)
//   INFO        board, rotation and panel size, one line
//   DOWN <id>   hold key <id> (row * 14 + col), reply "OK"
//   UP <id>     release it, reply "OK"
// tools/screenshot.py grabs a PNG; tools/remote.py drives the keys.
//
// Reply layout (little-endian):
//   "SCSHOT"  magic
//   u16 width, u16 height, u8 bits per pixel (4 or 16)
//   16 x {r,g,b}  palette (always sent, only meaningful at 4 bpp)
//   u32 length, then the sprite buffer exactly as M5GFX stores it
//
// Not built for the host tests: they get a no-op from host_stubs.cpp.
#include "ui.h"
#include "../app.h"
#include "../input/keys.h"
#include <stdlib.h>
#include <string.h>
#include <M5Cardputer.h>

namespace synth {

static void sendShot();

void uiServiceScreenshot() {
    static bool begun = false;
    static char line[24];
    static uint8_t len = 0;
    if (!begun) { Serial.begin(115200); begun = true; }

    while (Serial.available() > 0) {
        const char c = (char)Serial.read();
        if (c != '\n' && c != '\r') {
            if (len < sizeof(line) - 1) line[len++] = c;
            continue;
        }
        line[len] = 0;
        len = 0;
        if (strcmp(line, "INFO") == 0) {
            Serial.printf("INFO board=%d rot=%d w=%d h=%d panel=%dx%d off_rot=%d\n",
                          (int)M5.getBoard(), (int)M5.Display.getRotation(),
                          (int)M5.Display.width(), (int)M5.Display.height(),
                          (int)M5.Display.getPanel()->config().panel_width,
                          (int)M5.Display.getPanel()->config().panel_height,
                          (int)M5.Display.getPanel()->config().offset_rotation);
        } else if (strcmp(line, "SHOT") == 0) {
            sendShot();
        } else if (strncmp(line, "DOWN ", 5) == 0 || strncmp(line, "UP ", 3) == 0) {
            const bool down = line[0] == 'D';
            keysInject((uint8_t)atoi(line + (down ? 5 : 3)), down);
            Serial.write((const uint8_t*)"OK\n", 3);
        }
    }
}

static void sendShot() {
    M5Canvas& g = uiCanvas();
    const uint8_t* buf = static_cast<const uint8_t*>(g.getBuffer());
    const uint32_t len = buf ? (uint32_t)g.bufferLength() : 0;
    const uint16_t w = (uint16_t)g.width(), h = (uint16_t)g.height();
    const uint8_t bpp = SC_CANVAS_4BIT ? 4 : 16;

    Serial.write((const uint8_t*)"SCSHOT", 6);
    Serial.write((const uint8_t*)&w, 2);
    Serial.write((const uint8_t*)&h, 2);
    Serial.write(&bpp, 1);
    for (int i = 0; i < 16; ++i) {
        const uint8_t rgb[3] = {ui::kPalette[i].r, ui::kPalette[i].g, ui::kPalette[i].b};
        Serial.write(rgb, 3);
    }
    Serial.write((const uint8_t*)&len, 4);
    // Small chunks: the USB CDC TX buffer is modest, and write() returns
    // short rather than blocking forever when it is full.
    uint32_t sent = 0;
    const uint32_t start = millis();
    while (sent < len && millis() - start < 3000) {
        const uint32_t n = len - sent < 256 ? len - sent : 256;
        sent += Serial.write(buf + sent, n);
    }
    Serial.flush();
}

}  // namespace synth
