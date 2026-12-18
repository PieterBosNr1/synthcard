# Changelog

## Unreleased

Everything here was found on real hardware: the screen was read back over USB
(see below) and compared with what the code meant to draw. The host tests could
not see any of it, because their canvas stub drew nothing.

### Fixed

- **The tour came back on every boot.** `tourDone` was set and `settingsSave()`
  was called, but the flag was never written to or read from NVS.
- **The manual could not be paged.** `FN`+`/` and `FN`+`,` are advertised in
  its footer, but `FN` goes down first and arrives as a key of its own, which
  closed the manual before the page key came.
- **The last line of two manual pages was hidden.** DRUM and GLOBAL KEYS had
  ten lines; nine fit above the footer. GLOBAL KEYS lost "hold FN or SHIFT to
  see every key". A page now holds nine lines, enforced by the array size.
- **The key legend dropped entries and overlapped itself.** Three columns of
  76 px could not hold labels up to 78 px, and it stopped at 21 entries
  ("+3 more"). It is now two columns, paging by itself while the modifier is
  held. Its test never held a modifier, so the FN, SHIFT and CTRL layers had
  never been drawn under test.
- **The hint bar ran under the status on its right** on every screen (for
  example "HELRIT 808"). Hints now shrink to fit, dropping whole hints from the
  end.
- **SEQ:** "LEN 16  PG 1/1" ran into "PTN"; "STEP 01" ran into the NOTE field.
- **DRUM:** the choke marker was `0xB7`, which in Font0's code page 437 is a
  box corner, not a dot. The scroll arrows overlapped the lane names.
- **SONG, SETUP, manual:** "PICK PATTERN", "TYPE TO RENAME" and the manual's
  footer ran off the right edge.

### Added

- **Remote control over USB serial** (`ui/screenshot.cpp`): `SHOT` returns
  the screen, `DOWN <id>` / `UP <id>` hold and release a key.
  `tools/screenshot.py` saves a PNG; `tools/remote.py` presses keys by name.
- **A text layout check in the UI tests.** The canvas stub tracks where Font0
  text lands and fails on text that overlaps or touches other text, or runs
  off the screen.
