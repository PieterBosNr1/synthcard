#!/usr/bin/env python3
"""Grab the SynthCard screen over USB serial and save it as a PNG.

Usage: tools/screenshot.py [port] [out.png]
Port defaults to the first /dev/cu.usbmodem* (macOS) or /dev/ttyACM* (Linux).
Needs pyserial (pip install pyserial). See ui/screenshot.cpp for the protocol.
"""
import glob
import struct
import sys
import time
import zlib

import serial


def find_port():
    for pat in ("/dev/cu.usbmodem*", "/dev/ttyACM*"):
        ports = sorted(glob.glob(pat))
        if ports:
            return ports[0]
    sys.exit("no Cardputer serial port found; pass one explicitly")


def read_exact(s, n):
    out = bytearray()
    deadline = time.time() + 5
    while len(out) < n and time.time() < deadline:
        out += s.read(n - len(out))
    if len(out) < n:
        sys.exit(f"timed out: got {len(out)} of {n} bytes")
    return bytes(out)


def open_port(port):
    # Leave DTR/RTS alone: toggling them resets the ESP32-S3.
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = port, 115200, 0.5
    s.dtr = False
    s.rts = False
    s.open()
    # Opening the port can still reset the board on macOS; let it boot and
    # draw a frame before asking.
    time.sleep(1.5)
    return s


def grab_on(s):
    """Request one frame on an open port: (width, height, bpp, palette, buffer)."""
    s.reset_input_buffer()
    s.write(b"SHOT\n")
    s.flush()
    # Skip anything printed before the reply.
    window = b""
    deadline = time.time() + 5
    while not window.endswith(b"SCSHOT"):
        if time.time() > deadline:
            sys.exit("no reply: is the SynthCard firmware with screenshot support running?")
        window = (window + s.read(1))[-6:]
    w, h, bpp = struct.unpack("<HHB", read_exact(s, 5))
    pal = read_exact(s, 48)
    (length,) = struct.unpack("<I", read_exact(s, 4))
    return w, h, bpp, pal, read_exact(s, length)


def grab(port):
    s = open_port(port)
    try:
        return grab_on(s)
    finally:
        s.close()


def save_png(shot, path, scale=3):
    w, h, bpp, pal, buf = shot
    write_png(path, w, h, to_rgb(w, h, bpp, pal, buf), scale)


def to_rgb(w, h, bpp, pal, buf):
    rows = []
    if bpp == 4:
        stride = (w + 1) // 2
        for y in range(h):
            row = bytearray()
            for x in range(w):
                b = buf[y * stride + x // 2]
                i = (b >> 4) if x % 2 == 0 else (b & 0x0F)  # high nibble first
                row += pal[i * 3:i * 3 + 3]
            rows.append(bytes(row))
    else:  # RGB565, byte-swapped as M5GFX stores it
        for y in range(h):
            row = bytearray()
            for x in range(w):
                hi, lo = buf[(y * w + x) * 2], buf[(y * w + x) * 2 + 1]
                v = (hi << 8) | lo
                row += bytes(((v >> 11) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31))
            rows.append(bytes(row))
    return rows


def write_png(path, w, h, rows, scale=3):
    raw = bytearray()
    for row in rows:
        big = b"".join(row[x * 3:x * 3 + 3] * scale for x in range(w))
        for _ in range(scale):
            raw += b"\x00" + big

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", w * scale, h * scale, 8, 2, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        f.write(chunk(b"IEND", b""))


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else find_port()
    out = sys.argv[2] if len(sys.argv) > 2 else time.strftime("synthcard-%Y%m%d-%H%M%S.png")
    shot = grab(port)
    save_png(shot, out)
    print(f"{out}: {shot[0]}x{shot[1]}, {shot[2]} bpp")


if __name__ == "__main__":
    main()
