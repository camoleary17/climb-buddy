# Stoki

A pocket climbing pet for the M5Stack Core2. Log the session, and a pixel-art climber keeps the streak honest.

![Language: C++](docs/badges/language.png)
![Platform: M5Stack Core2](docs/badges/platform.png)

<p align="center">
  <img src="docs/hero.png" alt="Dusty the gecko, Kip the goat, Craggy the boulder, and Momo the monkey" width="796">
</p>

## What it does

Stoki lives on your chalk bag. On first boot the four friends arrive to the Roll Call jingle. Once you choose a climber, their [own intro and sound](tools/startup/README.md) play when you power on or reset. Wake from sleep to return directly to your session.

Pick Dusty, Kip, Craggy, or Momo. Log an attempt, a send, a warm-up, training or a rest. Climbing and training earn happiness. A logged rest restores energy and can protect your streak. The climber's mood follows, and so do the weather and the place they stand in. Log enough days and they grow through five stages, put on a bit of gear, and keep a streak.

All four climbers share one pet. Turn the board off and it still remembers who you picked, the happiness, and the record. The pictures live in the sketch, on the board's flash, at the size they were drawn.

![Dusty, Kip, Craggy, and Momo on a happy day, each in their own place](docs/places.png)

## Features

- Four guided workouts with saved plans, a 30-workout history, and independent vibration and audio controls
- Four climbers, each with a painted place, a mood, and a send that climbs and cheers
- One shared pet: happiness, energy, today's log, session counts, and a record saved on the board
- Optional grades from VB through V17 or 5.0 through 5.15d, one-tap retries and up to 30 sessions of history
- Five stages, from Rookie to Legend, with head gear that shows up on a level-up
- A 15-second undo, editable open sessions, an onboard clock and a progress screen
- Night from 9 pm to 7 am: the climber sleeps, and a night climb wears a headlamp
- A 7 pm call, with a short tune and a buzz, on a day with nothing logged
- The screen dims, then the board sleeps, so the battery lasts longer
- Rest Mode with a countdown, a vibration cue and four optional games

## Warm-up

Choose **Menu → Activities → Warm-up**. Adjust the duration, then start the guided timer or use Quick Log to record a warm-up you already completed.

| Set the timer | Follow the cues |
| --- | --- |
| ![Warm-up duration and vibration controls](sprites/previews/warm-setup.png) | ![The second stage of a one-minute warm-up](sprites/previews/warm-guide.png) |

## Training and Rest Mode

| Training | Rest Mode |
| --- | --- |
| ![Choose a workout](sprites/previews/training.png) | ![Choose a game or just rest](sprites/previews/rest-mode.png) |
| ![Recovery between sets](sprites/previews/recovery.png) | ![Watch a route in Beta Recall](sprites/previews/rest-recall.png) |
| ![Saved 4×4 results](sprites/previews/workout-history.png) | ![Quiet countdown](sprites/previews/rest-quiet.png) |

## Meet the crew

The four of them share one life. Switching climbers keeps the happiness, the energy, and the record, and the new climber wears their own gear for whatever stage the pet has reached.

### Dusty

![Dusty, a chalk-dusted gecko](docs/crew/dusty.png)

A chalk-dusted gecko on the canyon floor. Dusty jams fists in desert cracks and naps on sandstone. An attempt is a short cling on the main crack. A send climbs that crack and cheers on the rim.

### Kip

![Kip, a goat in a red helmet](docs/crew/kip.png)

A goat in a red helmet, with granite nerves and cloven hooves, at home on Half Dome. An attempt hops two ledges, slips, and shakes it off. A send hops ledge to ledge to the top.

### Craggy

![Craggy, a boulder with a chalk bag](docs/crew/craggy.png)

A boulder with a chalk bag. A rock who climbs rocks, waiting by the lavender crash pad. An attempt hops at the pad and slides off. A send tops out on the mossy boulder.

### Momo

![Momo, a monkey in an orange headband](docs/crew/momo.png)

A monkey in an orange headband, swinging tufa to tufa from a jungle shelf. An attempt reaches up and drops back. A send climbs to the upper shelf.

Gear starts at the stage after Rookie, and it turns when they turn. Dusty dresses for the sun: red shades, then a bucket hat, a cowboy hat, and a gold crown. Kip flies flags from the helmet: a gold pennant, a blue star flag, a red pennant beside it, then a crown. Craggy pulls on a blue beanie, then a pompom, a brush, and a crown. Momo tucks a pink flower into the headband, then a teal feather, a red feather, and a crown.

## Hardware

- An [M5Stack Core2](https://docs.m5stack.com/en/core/Core2) v1.3: ESP32, a 2.0 inch 320×240 touch screen, a speaker, a vibration motor, and an accelerometer for tilting Catch
- A USB-C cable that carries data
- A computer with the [Arduino IDE](https://www.arduino.cc/en/software) 2.x

The sketch runs from the board's flash. The board package is **M5Stack**, and the library is **M5Unified** (it asks for M5GFX alongside it). The clock, saved data, and sleep come with the ESP32 Arduino core.

Core2 v1.3 connects through a CH9102 USB chip. After you plug the board in, check **Tools > Port**. On Linux the port often looks like `/dev/ttyUSB0` or `/dev/ttyACM0`. If nothing new appears, install the CH9102 driver from the [M5Stack download page](https://docs.m5stack.com/en/download), unplug the board, and plug it back in. On macOS you may also need to allow the driver in System Settings.

## Getting started

1. Clone the repo.

   ```bash
   git clone https://github.com/camoleary17/climb-buddy.git
   cd climb-buddy
   ```

2. Open the sketch in the Arduino IDE with **File > Open**, and choose `climb-buddy/climb-buddy.ino`. The folder name matches the sketch name, which is what the IDE expects.

3. Add the M5Stack boards. Open **File > Preferences**. Next to **Additional boards manager URLs**, add this on its own line:

   ```
   https://static-cdn.m5stack.com/resource/arduino/package_m5stack_index.json
   ```

   Open **Tools > Board > Boards Manager**, search for `M5Stack`, and install **M5Stack** by M5Stack. Then choose **Tools > Board > M5Stack Arduino > M5Core2**.

4. Open **Tools > Manage Libraries**, search for `M5Unified`, and install **M5Unified** by M5Stack. If the IDE offers M5GFX at the same time, install that too.

5. Plug in the Core2 with the data cable, pick the new port under **Tools > Port**, and click **Upload**. The first compile takes a minute. When it finishes, the cave or the pet is on the screen.

If the screen asks for PSRAM, set **Tools > PSRAM** to **Enabled** and upload again. If upload fails on the port, close anything else that has it open, pick the port again, and retry.

`tools/compile.sh` compiles the same sketch from the command line and prints its size. It needs [arduino-cli](https://arduino.github.io/arduino-cli/) with the board package and library above. Flash the board with the IDE's Upload button.

```bash
arduino-cli config add board_manager.additional_urls https://static-cdn.m5stack.com/resource/arduino/package_m5stack_index.json
arduino-cli core update-index && arduino-cli core install m5stack:esp32
arduino-cli lib install M5Unified
tools/compile.sh
```

`tools/qa.sh` runs the checks, including a host simulator that plays the rules in the [device guide](docs/device-guide.md). A full run needs `arduino-cli` and takes a few minutes. `tools/qa.sh --quick` skips the Core2 builds.

## How to play

<p>
  <img src="sprites/previews/log-top.png" width="320" alt="Dusty's menu with Activities, Session, Progress, More, History and Climber">
  <img src="sprites/previews/grade-boulder-top.png" width="320" alt="The first page of boulder grades, with separate Cancel and Ungraded buttons">
</p>

Pick a climber in the cave and tap **CONFIRM**. If prompted, select each clock field, use **−** or **+** and tap **SAVE**. All four climbers share your record.

The three circles below the screen follow the buttons above them. On the home screen they are **ATTEMPT**, **MENU** and **SEND**. Slide off a button before lifting to cancel it.

- Tap **ATTEMPT** (+2) or **SEND** (+10). You can switch between them before saving. Tap a grade to record it. If a different day has started since the last open entry, choose **CONTINUE** or **NEW SESSION**. **USE LAST** repeats the grade shown, **UNGRADED** skips the grade, and **CANCEL** leaves the log unchanged. Use the arrows or swipe vertically to change pages.
- **RETRY** logs another attempt at the last graded climb. It stays visible with the receipt. **PREV SESSION** identifies a grade from an earlier visit. **SESSION** stays in its own spot. Tap **UNDO** within 15 seconds to reverse your latest log, edit or deletion. If the board says **NOT SAVED**, keep it powered and tap **RETRY SAVE**. **VIEW LOG** allows read-only review while a write is pending.
- **MENU → ACTIVITIES** opens **WARM-UP**, **TRAINING**, **BREAK TIMER** and **LOG REST**. The **REST?** bubble offers the last two choices.
- **WARM-UP** guides you through three stages of movement, traversing and easy climbing. Set 1–20 minutes, then tap **START**. At the end, tap **LOG WARM-UP** to save. Already warmed up? Choose **QUICK LOG**.
- **ACTIVITIES → TRAINING** opens [guided workouts](docs/device-guide.md#guided-training). Set a duration for 7-second hangs with 3 seconds off, track attempts and sends through four sets of four boulders with a rest timer, or try 10-second hangs and easy continuous ARC climbing. **QUICK LOG** records one training activity immediately. For multiple repeater sets, choose **SETS**. **HISTORY → USE PLAN** brings an earlier workout back to setup.
- **SESSION → VIEW / EDIT** lets you change a climb, switch an activity's type or delete an entry. Use **FILTER** to find matching entries. **BACK** and **HOME** keep the session open. Use **KEEP** to change an attempt to a send without reselecting its grade. Choose **END SESSION → SAVE & END** to finish.
- **MENU → HISTORY** shows three sessions per page, newest first. Tap a row for the breakdown. **NOW** marks the open session. A **+** marks activity on multiple dates. Reopening a session alone leaves its dates unchanged. Tap the latest closed session and **REOPEN** to make corrections before the next log. **LIMITS** explains how much history fits.
- When correcting the clock with open logs, review both dates and choose **KEEP DATES** or **MOVE & SAVE**.
- Tap the climber to pet them. Hold the scenery for 1.5 seconds or choose **MENU → CLIMBER** to change climbers.

Logging can add at most 100 happiness in a day, and the meter stops at 100. An unprotected day costs 10, at midnight if the board is on, or at the next boot if it is off. A new pet starts at 50. Those numbers live in `climb-buddy/rewards.h`.

The **HAPPY** meter is red at 30 or below, amber from 31 to 60, and green above 60. Sad is the grey place, with rain, and the climber slumped. Okay is a calm idle. Happy, they pace or bounce and a heart pops up. Energy starts at 100. Climbing and training spend it, a logged rest brings a lot back, and each new day brings a little. Below 35 the climber looks tired and a bubble asks **REST?**. A log still earns its points at any energy, including zero.

**MENU → PROGRESS** shows stage, days together, climbs, sends, streaks, weekly happiness and personal bests. Tap **PYRAMID** for sends by grade. Swipe or tap **NEXT** to see additional grades. **MORE** contains the clock, Rest Mode, settings and help.

Tap **BREAK TIMER** within 15 seconds of an attempt or choose **MENU → MORE → REST MODE**. Set the break length, then tap **START REST**. Play **Beta Recall**, **Gear Pairs**, **Stick It** or **Catch**, or pick **JUST REST**. The same countdown runs throughout the break. Two short vibrations mark the end. A timed break leaves your log and pet stats alone. Use **MENU → ACTIVITIES → LOG REST** to log a rest activity.

From 9 pm to 7 am the place switches to its night picture, the climber sleeps at home, and an attempt or a send is a night climb in a headlamp. At 7 pm, if the day has nothing logged, the board calls: the screen lights, a short tune plays, the board buzzes, and the climber waves. Leave it alone and the screen dims after a minute, then the board sleeps after 90 seconds in the gym or five minutes at the crag. A tap wakes it.

Growth counts protected days. A logged rest can protect up to two days per Monday week. A day with several logs still counts once. The pet starts as Rookie, then Scrambler at 3 logged days, Sender at 7, Crusher at 30, and Legend at 100. The log that reaches a new stage plays a short **LEVEL UP!**.

The board saves the pet and history together. This release imports older saves, including the earlier Rest Mode journals. Avoid downgrading after upgrading. Logging detailed workouts creates a version 6 save. A session can span multiple days and restarts. Entries carried over from the old grade history remain visible and read-only. See the device guide for storage limits.

The clock, the evening call's quiet hours, and the full grade and history rules are in the [device guide](docs/device-guide.md).

## Project structure

```
climb-buddy/            Arduino sketch: climb-buddy.ino, grades, and session history
climb-buddy/generated/  sprites and scenes as RGB565 arrays for the display
art/                    source pixel art: sprites, backgrounds, gear, and UI frames
art/pipeline/           the scripts that paint the scenes
sprites/previews/       simulator shots and short loops of each climber
tools/                  art conversion, compile.sh, and the check scripts
tools/sim/              a host simulator that uses the Core2's drawing code
fonts/                  Press Start 2P, the 8px font on the screen
docs/                   pictures for this page, and the longer device guide
```

After a PNG or a ledge in `climb-buddy/layout.h` changes, run `python3 tools/convert_art.py` (it needs Pillow) and upload again. `art/HOW_THE_ART_WAS_MADE.md` is the note on how the scenes were painted.

## Credits

Made by [Cameron O'Leary](https://github.com/camoleary17), who runs operations at a climbing gym. The climbers, their places, and their gear are original pixel art. Text on the screen uses [Press Start 2P](fonts/OFL.txt) by the Press Start 2P Project Authors, under the SIL Open Font License.
