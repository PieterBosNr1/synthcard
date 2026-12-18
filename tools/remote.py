#!/usr/bin/env python3
"""Drive SynthCard over USB: press keys by name and grab screenshots.

    from remote import Remote
    with Remote() as r:
        r.press("enter")               # tap a key
        r.press("fn", "2")             # chord: hold FN, tap 2
        r.hold("fn", seconds=1.2)      # hold long enough for the key legend
        r.shot("drum.png")

Keep one Remote open for a whole session: opening the port can reset the
board. Needs the firmware's remote support (ui/screenshot.cpp) and pyserial.
"""
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import screenshot  # noqa: E402

# Cardputer keyboard, row by row, 14 keys each; id = row * 14 + col.
ROWS = [
    ["`", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=", "bksp"],
    ["tab", "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "[", "]", "\\"],
    ["fn", "shift", "a", "s", "d", "f", "g", "h", "j", "k", "l", ";", "'", "enter"],
    ["ctrl", "opt", "alt", "z", "x", "c", "v", "b", "n", "m", ",", ".", "/", "space"],
]
KEY_IDS = {name: r * 14 + c for r, row in enumerate(ROWS) for c, name in enumerate(row)}


class Remote:
    def __init__(self, port=None):
        self.s = screenshot.open_port(port or screenshot.find_port())

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()

    def close(self):
        for kid in KEY_IDS.values():  # never leave a key stuck down
            self._send(f"UP {kid}")
        self.s.close()

    def _send(self, cmd):
        self.s.reset_input_buffer()
        self.s.write((cmd + "\n").encode())
        self.s.flush()
        deadline = time.time() + 2
        buf = b""
        while b"OK\n" not in buf and time.time() < deadline:
            buf += self.s.read(1)

    def down(self, key):
        self._send(f"DOWN {KEY_IDS[key]}")

    def up(self, key):
        self._send(f"UP {KEY_IDS[key]}")

    def press(self, *keys, gap=0.12, after=0.25):
        """Hold every key but the last, tap the last, release in reverse."""
        for k in keys:
            self.down(k)
            time.sleep(gap)
        for k in reversed(keys):
            self.up(k)
            time.sleep(gap / 2)
        time.sleep(after)

    def hold(self, *keys, seconds=1.0):
        for k in keys:
            self.down(k)
        time.sleep(seconds)

    def release(self, *keys):
        for k in keys:
            self.up(k)

    def type(self, *keys, **kw):
        for k in keys:
            self.press(k, **kw)

    def shot(self, path=None, scale=3):
        frame = screenshot.grab_on(self.s)
        if path:
            screenshot.save_png(frame, path, scale)
        return frame
