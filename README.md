# climb-buddy

A pocket climbing pet for the M5Stack Core2. Log the session, and a pixel-art climber keeps the streak honest.

![Language: C++](docs/badges/language.png)
![Platform: M5Stack Core2](docs/badges/platform.png)

<p align="center">
  <img src="docs/hero.png" alt="Dusty the gecko, Kip the goat, Craggy the boulder, and Momo the monkey" width="796">
</p>

## What it does

Showing up is the whole sport. climb-buddy is a small game you can keep by the chalk bag: you tell it what you did today, and one of four climbers lives with that record.

Pick Dusty, Kip, Craggy, or Momo. Log an attempt, a send, a warm-up, training, endurance, or a rest. Happiness rises when you log, and it drops when a day goes by with nothing written down. The climber's mood follows, and so do the weather and the place they stand in. Log enough days and they grow through five stages, put on a bit of gear, and keep a streak.

All four climbers share one pet. Turn the board off and it still remembers who you picked, the happiness, and the record. The pictures live in the sketch, on the board's flash, at the size they were drawn.

![Dusty, Kip, Craggy, and Momo on a happy day, each in their own place](docs/places.png)

## Features

- Four climbers, each with a painted place, a mood, and a send that climbs and cheers
- One shared pet: happiness, energy, today's log, session counts, and a record saved on the board
- A grade on every attempt and send, boulder VB through V17 or rope 5.0 through 5.15d, and a history of the last 30 sessions
- Five stages, from Rookie to Legend, with head gear that shows up on a level-up
- A 15-second undo, an onboard clock, and a stats sheet for days together, climbs, sends, and streaks
- Night from 9 pm to 7 am: the climber sleeps, and a night climb wears a headlamp
- A 7 pm call, with a short tune and a buzz, on a day with nothing logged
- The screen dims, then the board sleeps, so the battery lasts longer
- Catch, a 25-second tilt game opened from the log sheet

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

The first time the board turns on, it opens a cave. Tap a climber, read the short note, and press **CONFIRM**. **BACK** on that note returns to the cave. If the clock has never been set, the time screen comes next, and **CANCEL** stays dim so the pet starts on a real date. A later boot skips a step the board has already saved.

Every button darkens under your finger and acts when you lift. Slide off before you lift to cancel. The three circles on the bezel under the screen are **ATTEMPT**, **LOG**, and **SEND**.

- **ATTEMPT** logs an attempt. A grade sheet opens first. Happiness goes up by 2 once you pick a grade or tap **SKIP**.
- **SEND** logs a send. The same sheet opens, titled **SEND**. Happiness goes up by 10, and the climber climbs, cheers, and comes home.
- That sheet has **BOULDER** (VB through V17) and **ROPE** (5.0 through 5.15d). Three rows show, and a drag scrolls the rest. **SKIP** logs the climb with no grade. **CANCEL** closes the sheet and logs nothing. **SEND** stays dim. The sheet remembers the last list you used and the last grade you picked on it.
- **LOG** opens the log sheet. Warm-up is +3, training is +5, endurance is +5, and rest adds no happiness.
  A rest protects the day from the daily drop on at most two days of the Monday week. A climb, warm-up, training, or endurance protects the day and does not use those days.
  **N ATT M SEND** on the title line shows today's attempts and sends, and it turns gold when today's happiness hits the cap of 100.
  **SESSION** shows this session's counts. Tap **END SESSION**, then **CONFIRM**, to start those counts over. **BACK** leaves the counts as they are. Under the tiles: **CLIMBER**, **CLOCK**, **STATS**, and **PLAY**. **HISTORY** is the wide tile under them. Drag the sheet to bring it up.
- Tap the climber to pet them. They hop, two hearts float up, and the numbers stay where they are.
- Hold the play screen for about a second and a half to open the cave again. **BACK** there keeps the current climber.
- For 15 seconds after a log, **UNDO** sits at the top right. Tap it to take that log back, grade included.

Logging can add at most 100 happiness in a day, and the meter stops at 100. A day with nothing logged costs 10, at midnight if the board is on, or at the next boot if it is off. A new pet starts at 50. Those numbers live in `climb-buddy/rewards.h`.

The **HAPPY** meter is red at 30 or below, amber from 31 to 60, and green above 60. Sad is the grey place, with rain, and the climber slumped. Okay is a calm idle. Happy, they pace or bounce and a heart pops up. Energy starts at 100. Climbing and training spend it, a logged rest brings a lot back, and each new day brings a little. Below 35 the climber looks tired and a bubble asks **REST?**. A log still earns its points at any energy, including zero.

With no sheet, cave, or Catch open, the bottom of the play scene shows **N ATT M SEND** for today and the last grade logged today when there is one.

**STATS** is the record: stage, days together, climbs, sends, the streak, and this week's happiness. **PLAY** starts Catch. Holds drop for 25 seconds, and you tilt the board to run the climber along the pad. A hold scores 1 and a gold hold scores 3. The score lasts until the board restarts, and the pet's happiness stays as it was.

From 9 pm to 7 am the place switches to its night picture, the climber sleeps at home, and an attempt or a send is a night climb in a headlamp. At 7 pm, if the day has nothing logged, the board calls: the screen lights, a short tune plays, the board buzzes, and the climber waves. Leave it alone and the screen dims after a minute, then the board sleeps after 90 seconds. A tap wakes it.

Growth is counted in logged days, rest included. A day with several logs still counts once. The pet starts as Rookie, then Scrambler at 3 logged days, Sender at 7, Crusher at 30, and Legend at 100. The log that reaches a new stage plays a short **LEVEL UP!**.

**HISTORY** lists the last 30 sessions, newest first, two at a time. **2 OF N** shows when there are more. The one still open is **NOW**. A closed one shows its date, and a **+** when it ran past midnight. Each row shows the date and the short counts, and the hardest grade on a second line. Tap a row for that session: boulder grades and rope grades, sends then attempts, and a count of climbs with no grade. An attempt or a send opens a session. Warm-up, training, endurance, and rest do not. The session stays open across midnight and closes when you confirm **END SESSION**. Undo of the last climb takes that grade back out. If it was the only climb, the session goes too. The log sheet shows **MORE** at the bottom while **HISTORY** is still below it, and **MORE** goes away once the sheet scrolls.

The board saves the pet and the grade history together, so a power cut keeps both or keeps the previous save. A board that ran an older version of the sketch keeps its numbers and starts with an empty history.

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
