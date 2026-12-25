# CarPlay's picture on the factory head-up display (experiment)

Goal: show CarPlay on the windshield head-up display of a BMW with CIC and a factory HUD (first target: F30).

**Status: never shown on a real windshield.** It works on the virtual HUD below, which is a model with assumptions.
The encoder alone was run in an emulated CIC (QNX 6.3.2, SH7785) and gave the same bytes as on a PC. The
plugin's library loads there too, but its HUD code has only run on a PC, with a simulated car (`plugin_test.py`).

![Output of the virtual HUD](virtual-hud.png)

## How it works

In an emulated CIC only one display could be opened, so no direct video output to the HUD was found. The CIC can send
drawing commands over MOST to function block `0x82`. `src/plugin/hud_view.h` therefore:

1. shrinks the picture to at most 126 x 126 cells, the size of the arrow area
2. keeps strokes (roads, text, arrows), as white or red
3. cuts them into rectangles and sends each as a filled polygon, into the hidden one of two buffers, then switches

A picture is about 4 to 13 KB. At 7 KB/s (measured by others on an NBT car, not on a CIC) that is 0.6 to 2 s per
picture: a slow, simplified view, not video. The plugin sends at about half that speed.

## Try it on a PC

Needs Python 3 with Pillow 10.1 or later, and a C++ compiler. From this directory:

    python testpic.py
    g++ -O2 -w -I../../src/plugin hudview_encode.cpp -o encode
    ./encode testpic.uyvy out.bin 400 0 0 1280 480 120 0 720 480 805 0 475 240
    python show.py out.bin virtual-hud.png

`python plugin_test.py` (needs `g++`) runs the plugin's own code with a simulated car: standing, moving, guidance by BMW or
the phone, a cluster that refuses.

## The switch

`CPLSET/hudview.on`, off unless the file is there. It also needs `arrows.on`. Its content is `mode white red most`:

| Field | Meaning | Default |
|---|---|---|
| mode | 1 colour test card, 2 whole picture, 3 map, 4 next-turn card | 1 |
| white, red | the terminal's colour numbers, 0 to 19 | 4 4 |
| most | rectangles per picture, 16 to 400 | 120 |

Start with the test card. It draws colours 0 to 19, five per row, starting top left: note which are white and red.
It shows only while the car stands with a known GPS speed, and while neither BMW nor the phone guides.
Untested in a car: at your own risk, parked, and only if you know how to restore your CIC.

## Help wanted

- Which colour numbers are white and red on a real HUD?
- How many polygons does one area take, and how fast is the bus on a CIC?
- Is there a larger drawing area, or a way to send bitmaps?
- How does the cluster feed the HUD its picture on an F30?
- MOST traces of function block `0x82`, code review, testers with CIC and a factory HUD

Known flaws: filled shapes can come out hollow (see the arrow head above), yellow road shields can turn red.
Please post no BMW firmware, VINs or MFi files.

## Credits

Based on [FullBashes/bmw-cic-mmi](https://github.com/FullBashes/bmw-cic-mmi), whose turn arrows (`hud_arrow.h`) already
use this channel; also on published findings by Pedro98XX and JayJay3071. GPL-3.0, as the rest of `cpl/`.
