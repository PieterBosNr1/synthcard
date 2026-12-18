# SynthCard

![license](https://img.shields.io/badge/license-MIT-blue)

A standalone pocket groovebox for the M5Stack Cardputer ADV: synth, drum machine, step sequencer, arranger and effects, with no phone, DAW or MIDI host needed.

## Video and guide

[![How to play SynthCard (video)](https://img.youtube.com/vi/mY9e4pczvQ4/maxresdefault.jpg)](https://youtu.be/mY9e4pczvQ4)

A four-minute walkthrough of how to play it is on [YouTube](https://youtu.be/mY9e4pczvQ4). The [SynthCard project page on makemachine.nl](https://www.makemachine.nl/projects/synthcard-cardputer/) covers the same ground in writing, with screenshots of every screen and an overview of how this repository is laid out.

## Features

- Eight-voice synth with six engines (analog, FM, wavetable, pluck, organ, chip) and 48 factory presets
- Twelve fully synthesised drum lanes in twelve kits, no samples
- Eight patterns of 1-64 steps, live recording, and a 64-slot song chain
- Scale lock, chord mode, arpeggiator, and beat/bassline/melody/sound generators
- Delay, plate reverb, chorus, tilt EQ, compressor and limiter
- Projects saved to the SD card as `/synthcard/<NAME>.SCP`
- On-screen key legend: hold `FN` or `SHIFT` to see what the keys do on the current screen

## Hardware

M5Stack Cardputer ADV (ESP32-S3, 8 MB flash, no PSRAM). The firmware refuses to run on other boards. A microSD card is optional and only used to save projects. Audio is mono through the built-in speaker.

## Install

A built `SynthCard.bin` is kept in the repo root.

- M5Launcher / OTA: point it at `https://raw.githubusercontent.com/PieterBosNr1/synthcard/main/SynthCard.bin`.

This is a fork with a few fixes, listed in [CHANGELOG.md](CHANGELOG.md), among them the screen showing in portrait with newer M5GFX versions. SynthCard itself was written by meister5: the original repository is [meister5/synthcard](https://github.com/meister5/synthcard), and its build is at `https://raw.githubusercontent.com/meister5/synthcard/main/SynthCard.bin`.
- esptool or M5Burner: build with `tools/package.sh` and flash the merged image at offset 0.

```bash
esptool --chip esp32s3 write_flash 0x0 dist/SynthCard-merged.bin
```

## Usage

Without a modifier the bottom two rows are a 17-key piano. Full reference in [CONTROLS.md](CONTROLS.md) and on the device under `FN`+`ENTER`.

| Key | Action |
| --- | --- |
| `` ` `` | manual for the current tab |
| `SPACE` | play / stop |
| `\` | record (hold `BKSP` to erase) |
| `TAB` | change mode |
| `Z X C V B N M , . /` and `S D G H J L ;` | piano keys; `-` / `=` change octave |
| `O` / `P`, `[` / `]` | select parameter, change value |
| `FN` + `1`-`7` | jump to PLAY, DRUM, SEQ, SOUND, FX, SONG, SETUP |
| `FN` + `Q` `W` `E` | random drums, bass, lead |
| `CTRL` + `Z` | undo (again to redo) |

More on modes, engines, drums, the audio engine, the project format and known limitations: [docs/REFERENCE.md](docs/REFERENCE.md).

## Build

```bash
arduino-cli core install m5stack:esp32
arduino-cli lib install M5Unified M5Cardputer
tools/package.sh   # writes dist/SynthCard.bin and dist/SynthCard-merged.bin
```

Or flash directly: `arduino-cli upload -p /dev/ttyACM0 --fqbn m5stack:esp32:m5stack_cardputer:PSRAM=disabled SynthCard`.

Host tests need no Arduino: `make -C test all-tests`.

## License

MIT. See [LICENSE](LICENSE).
