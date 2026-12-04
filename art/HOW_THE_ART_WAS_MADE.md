# climb-buddy art v2 (for Cameron's approval, not in the repo yet)

- overview.png: 4 characters x sad/okay/happy/send, 2x device scale (each cell is 640x480 = the 320x240 Core2 screen)
- gifs/<name>_<mood>.gif and gifs/<name>_all.gif: animated in-scene previews at 2x, 8 fps (125 ms/frame)
- sprites/<char>_<pose>.png: 80x80 RGBA, native 1x. Poses: happy, happy_hop, okay, okay_alt, sad, sad_alt, send_climb, send_cheer
- backgrounds/<char>_{happy,okay,sad}.png: 320x180 native (the scene area between the 20px status bar and the 40px button bar)
- sprites_sheet_6x.png: all sprite frames at 6x for inspection
- gen/: raw generated sources (sprite sheets on magenta, habitat paintings)
- pipeline/: sprites.py -> backgrounds.py -> compose.py (run with .venv/bin/python)

Pipeline: generated sheet -> magenta key (flood from edges) -> per-character palette (median cut + accent slots + forced white/black for eyes)
-> mode-vote downscale (each output pixel takes the most common palette colour in its block, eye whites/pupils weighted x2.2)
-> orphan/pinhole cleanup -> 1px dark outline on silhouette edges -> bottom-aligned on 80x80 canvas.
Backgrounds: 1280x720 -> mood grade -> 32 colour median cut + up to 4 protected vivid colours -> mode-vote to 320x180. Sad variant removes the sun, desaturates to ~30% and darkens; rain is drawn per frame.
