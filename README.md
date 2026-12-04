# climb-buddy
Fun interactable game-like program meant to keep climbers accountable. M5Stack Core2 compatible.

A tiny climbing pet for the M5Stack Core2. Pick one of four climbers. Each one lives in their own place and moves around in it. Log attempts and sends by tapping the screen. Happiness goes up, the mood changes, and a send makes that climber do something only they do.

The pictures are stored in the sketch, so no SD card is needed. The climber you picked is saved on the board. Happiness is not saved yet.

![The four places](sprites/previews/scenes.png)

## Hardware

You need:

- An M5Stack Core2 v1.3 (ESP32, 2.0 inch 320x240 touch screen)
- A USB-C cable that carries data, not a charge-only cable
- A computer with the Arduino IDE

No SD card is needed. The sketch runs from the board's flash.

## Set up the Arduino IDE

1. Install the [Arduino IDE](https://www.arduino.cc/en/software) (2.x is fine) if you do not have it yet.
2. Open **File > Preferences**. Next to **Additional boards manager URLs**, click the icon on the right. Paste this URL on its own line, then click OK:

   `https://static-cdn.m5stack.com/resource/arduino/package_m5stack_index.json`
3. Open **Tools > Board > Boards Manager**. Search for `M5Stack`. Install **M5Stack** by M5Stack. This download is large and can take a few minutes.
4. Open **Tools > Board > M5Stack Arduino** and choose **M5Core2**.
5. Open **Tools > Manage Libraries**. Search for `M5Unified`. Install **M5Unified** by M5Stack. If the IDE asks to install dependencies (M5GFX), say yes.

### If no port shows up

Core2 v1.3 talks to the computer through a CH9102 USB chip. After you plug it in, check **Tools > Port**.

- If a port appears, you are set. On Linux it often looks like `/dev/ttyUSB0` or `/dev/ttyACM0`.
- If nothing new appears, install the CH9102 driver from the [M5Stack download page](https://docs.m5stack.com/en/download), then unplug the board and plug it back in. On macOS you may also need to allow the driver in System Settings. The cable has to be a data cable. A charge-only cable will power the screen and still never show a port.

The Core2 product page has the same notes: [M5Stack Core2](https://docs.m5stack.com/en/core/Core2).

## Upload

1. Plug the Core2 into the computer with the USB-C data cable.
2. In the Arduino IDE, choose **File > Open** and open `climb-buddy/climb-buddy.ino`. The folder name matches the sketch name, which is what the IDE expects. The other files in that folder show up as tabs. That is normal.
3. Check **Tools > Board** is **M5Core2**, then pick the new port under **Tools > Port**.
4. Click the Upload button (the arrow). The first compile takes a minute. When it finishes, the pet should show up on the screen.

If upload fails with a port error, close anything else that might be using the port (a serial monitor from an old window), pick the port again, and retry.

## How to use this version

The first time you turn the board on, it asks you to pick a climber. **PREV** and **NEXT** walk through the cast. **PICK** saves that climber on the board. Next time you turn it on, the same climber is waiting.

Happiness starts at 50 and cannot go above 100.

- Tap the **left** half of the screen to log an attempt. Happiness goes up by 2. The climber does a small try that does not stick.
- Tap the **right** half to log a send. Happiness goes up by 10. The climber does their own send move, then the place loops so they can go again.
- Press and hold anywhere on the scene for about half a second to open the picker again. A hold does not also log a climb.
- **ATTEMPT** and **SEND** label the two halves, along the bottom.

Mood uses the same cutoffs as the first text-face version:

- **Sad** at 30 or below. The climber slumps and mostly stays put. The sky is grey and it rains.
- **Okay** from 31 to 60. A calm version of their idle move.
- **Happy** above 60. The same move, faster, with a bigger bounce, and a sunnier sky.

Turning the board off forgets the happiness number. It remembers the climber.

## The cast

- **Dusty** is a chalk-dusted gecko on a sandstone canyon wall. They scurry along a crack. A send races up to the next crack.
- **Kip** is a mountain goat in a red helmet. They walk a ledge on a big face. An attempt is a hop that falls short. A send climbs to the next ledge.
- **Crag** is a little boulder with a blue chalk bag, at a forest bouldering spot. They waddle on the crash pad. A send tops out on the mossy boulder.
- **Momo** is a monkey in an orange headband, on a limestone tower in the trees. They swing between vines. A send swings up to a higher branch.

## Adding a character

Two pieces make a climber: the drawing, and the scene.

The drawing is a Piskel C file. The scene is a normal tab, like `kip_scene.h`, full of rectangles and the movement rules. You can change a sky color or a ledge by editing the scene tab. You do not have to touch the long lists of numbers unless you are replacing the drawing.

### Drawing in Piskel

Piskel is free and runs in the browser: [piskelapp.com](https://www.piskelapp.com).

1. Create a sprite and set the size to **32 by 32**.
2. Draw **8 frames**, in this order:
   1. sad
   2. sad, eyes closed
   3. okay
   4. okay, eyes closed
   5. happy
   6. happy, eyes closed
   7. celebrate (the send pose)
   8. celebrate, second frame
3. Leave the checkerboard background empty. If you fill it with white, the climber will have a white box around them.
4. Use the pencil. Soft brushes make extra colors and fuzzy edges.
5. Click the sprite name at the top of Piskel (it may say New Piskel) and name it `Dusty`, `Kip`, `Crag`, or `Momo`. The export uses that name. `Dusty` and `dusty` both work.
6. Open **Export** on the right, choose the **Others** tab, and download the **C file**. Piskel always exports this at 1x, which is what we want.
7. The download is named something like `dusty.c`. Rename it to `dusty.h` and use it to replace `climb-buddy/dusty.h`. Do not also leave the `.c` file in the `climb-buddy` folder. Arduino would compile that extra copy on its own, and the sketch would not see it, because Piskel marks the data `static`.

The sketch checks the size when it compiles. If the sprite is not 32 by 32, or does not have 8 frames, the error points back here.

Layers are fine while you draw. The C file flattens them.

### A PNG instead of a C file

If you already have a PNG strip (8 frames of 32x32, left to right, top to bottom), this writes the same kind of file Piskel would:

```bash
pip install pillow
python3 tools/png_to_sprite.py sprites/dusty.png Dusty climb-buddy/dusty.h
```

Transparent pixels stay transparent. The script does not smooth the art.

### Changing the scene

Open the matching tab, for example `kip_scene.h`. The comment at the top says what the idle, attempt, and send do. Colors are normal red, green, and blue numbers passed to `rgb565`. Movement uses `walkX`, `hopUp`, and `climbFeet` from `scene.h`.

To add a fifth climber, copy one scene tab, include it from `climb-buddy.ino`, add a line to `kCharacters` in `characters.h`, and add them to the two `if` chains in the sketch (`drawWorld` and `notifyClimb`).

## Roadmap

- Happiness slowly drops when you are not climbing.
- Save happiness on the board. The climber you picked is already saved.
- A screen for today's attempts and sends.
- A 3D-printed case shaped like a climbing hold.
