# Stoki startup playback

The Core2 runs one intro from `setup()` after reading the saved character and sound flag. The existing cave, clock and home routes take over after playback. Selecting another climber changes the next startup. Light sleep never restarts the intro.

| Saved index | Intro | Movement | Heart relative to Dusty | Duration |
| --- | --- | --- | --- | --- |
| 0 · Dusty | Top Out | Soft Pads | Original | 2.20 s |
| 1 · Kip | Ledge Leap | Tiny Hooves | +3 semitones | 2.30 s |
| 2 · Craggy | Chalk Pop | Crash Pad | −3 semitones | 2.40 s |
| 3 · Momo | Vine Swing | Soft Swoop | +5 semitones | 2.30 s |
| Missing or invalid | Group welcome | Roll Call jingle | Closing chord | 2.60 s |

## Building

The Arduino sketch contains the generated data. Build it normally for the M5Stack Core2 with the default 16 MB partition layout and PSRAM enabled. No asset upload or SD card is needed. Keep flash erasure disabled to preserve the saved climber and history.

To change the animation, edit `motion.js`, `grid.cjs`, `welcome.js` or the assets in `art/startup`. All five WAVs use mono signed 16-bit PCM at 24 kHz, including the lead-in silence. The group welcome plays `welcome.wav` (Roll Call) on its own. Each arrival gets one note and the chord plays when the heart appears.

From the repo root, run `node tools/startup/pack.cjs` with Playwright and its Chromium installed. Set `STOKI_PLAYWRIGHT` to the Playwright module path if it is outside Node's search path. The packer renders 320 × 240 frames at 30 fps, writes `climb-buddy/startup_data.h` and saves the welcome frames and PCM under `build/startup`. Commit the generated header with the edited inputs. Avoid hand edits to the header.

The display receives byte-swapped RGB565 from the existing canvas. Every frame has a bounding box plus skip, run and palette commands. A 1 KiB sliding window decodes those commands directly into the canvas. Playback uses elapsed time to catch up after long screen transfers. The speaker reads PCM from flash, then shuts down and restores its previous volume.

## Verification

Run `node tools/startup/pack.cjs --check` to verify the generated header against the source art, motion and audio.

The regular host simulator enters the app immediately to keep its interaction schedules deterministic. Exercise the firmware player separately with a C++17 compiler.

```sh
mkdir -p build/startup
g++ -std=c++17 -O2 tools/startup/test.cpp -o build/startup-test
build/startup-test build/startup
```

The optional directory argument writes a raw big-endian RGB565 frame stream and a little-endian PCM stream per index. The test covers selection, missing and invalid saves, slow transfers, a timer rollover, muted playback, speaker failure, restoring the previous volume and the final frame.

On a board with no saved climber, check that all four arrive before selection. Confirm a climber, reset, and check the intro and transition to the clock or home screen. Repeat for each climber. Check **SOUND** off, then wake after light sleep. An existing save does not need to be cleared for the host test.
