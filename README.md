# climb-buddy
Fun interactable game-like program meant to keep climbers accountable. M5Stack Core2 compatible.

A tiny climbing pet that lives on the Core2 screen. Log attempts and sends by tapping the screen. Happiness goes up, and the face changes with it. This is the first version: a text face, no saving yet.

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
2. In the Arduino IDE, choose **File > Open** and open `climb-buddy/climb-buddy.ino`. The folder name matches the sketch name, which is what the IDE expects.
3. Check **Tools > Board** is **M5Core2**, then pick the new port under **Tools > Port**.
4. Click the Upload button (the arrow). The first compile takes a minute. When it finishes, the pet should show up on the screen.

If upload fails with a port error, close anything else that might be using the port (a serial monitor from an old window), pick the port again, and retry.

## How to use this version

Happiness starts at 50 and cannot go above 100.

- Tap the **left** half of the screen to log an attempt. Happiness goes up by 2.
- Tap the **right** half to log a send. Happiness goes up by 10.
- The face is `T_T` at 30 or below, `o_o` from 31 to 60, and `^_^` above 60.
- **ATTEMPT** and **SEND** sit along the bottom so you can see which half is which.
- The screen redraws on each tap.

Turning the board off forgets the number. Saving comes later.

## Roadmap

- Happiness decays over time, so the pet needs regular climbing.
- Save state to flash so it survives restarts.
- A pixel sprite pet in place of the text face.
- A screen for today's attempts and sends.
- Eventually, a 3D-printed case shaped like a climbing hold.
