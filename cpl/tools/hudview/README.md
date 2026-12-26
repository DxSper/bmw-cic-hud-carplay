# CarPlay's picture on the factory head-up display (experiment)

Goal: show CarPlay on the windshield head-up display of a BMW with CIC and a factory HUD (first target: F30).

**Status (25 Dec 2026): strokes of CarPlay's picture (roads of the map) were drawn on the windshield of an F30 (CIC, factory
HUD), standing.** Only in the small arrow area, about 126 x 60 cells, not over the whole head-up display. Hard to read so far:
many strokes are missing or broken, text is not legible. A way to send real pictures is ready but not tried in a car, see below.

![CarPlay's picture on an F30's windshield, four moments](windscreen-carplay.jpg)

CarPlay's home screen, a part of it: two rows of icons with their labels as bars.

![CarPlay's home screen on the windshield](windscreen-home.jpg)

The test card before it, which gave the colours and the visible part:

![The test card on an F30's windshield](windscreen-test-card.jpg)

What that photo and one of a straight arrow say:

- One area can hold several colours. Drawn in rows of five from 0: **7 is white, 8 is red**, 2 to 6 and 11 are oranges
  (3 is darker). all others (0, 1, 9, 10, 12 to 19) gave no light.
- **Only lines down to about 76 of the 126 show.** Colour 11's square (64 to 84) and the arrow's stem (40 to 107) are both
  cut there. Above line 16 nothing was tried.
- So the picture goes into lines 16 to 76. The stock turn arrows lose their lower part on this car, too.

The encoder alone was run in an emulated CIC (QNX 6.3.2, SH7785) and gave the same bytes as on a PC. The
plugin's library loads there too. Its HUD code runs on a PC with a simulated car (`plugin_test.py`) and in that one F30.

![Output of the virtual HUD](virtual-hud.png)

## How it works

In an emulated CIC only one display could be opened, so no direct video output to the HUD was found. The CIC can send
drawing commands over MOST to function block `0x82`. `src/plugin/hud_view.h` therefore:

1. shrinks the picture to at most 126 x 60 cells, the part of the 126 x 126 arrow area that was seen to show
2. keeps strokes (roads, text, arrows), as white or red
3. cuts them into rectangles and sends each as a filled polygon, into the hidden one of two buffers, then switches

A picture is about 4 to 13 KB. At 7 KB/s (measured by others on an NBT car, not on a CIC) that is 0.6 to 2 s per
picture: a slow, simplified view, not video. The plugin sends at about half that speed. In the F30
a new picture came every 2 to 5 seconds (10 commands at a time; now 20, not timed in a car yet). **The log shows no answer at all
from the cluster, neither good nor bad**, so "nothing was refused" says nothing about the areas that stayed dark.
Area 1, the frame around BMW's navigation areas there, showed neither dots nor the picture. The other areas are still to be tried.

### Next: real pictures (modes 8 to 10, not tried in a car yet)

![CarPlay as pictures of 250 x 116 points, in the virtual HUD](virtual-hud-pictures.png)

*Made-up map, virtual HUD. Left the test cards, then the whole picture and a closer part.*

- **[nguyentoron/nbtevo-hud-sport](https://github.com/nguyentoron/nbtevo-hud-sport) shows whole pictures in full colour on the
  factory HUD of an F30**, about 3 a second. That car has an NBT Evo and an M3's 6WA cluster, not a CIC. They go to area 19,
  250 x 116 points, with `C05`. According to that project the cluster's program takes pictures in areas 19 and 20 only.
- BMW's navigation on this CIC has the same way out: a junction view for the colour head-up display, sent in pieces with 32-bit run
  lengths into areas it asks for as `1.JunctionView` and `2.JunctionView`, in the frame `TopFrame3`. It asks only if
  `JUNCTION_VIEW_HUD` is coded. In our F30 it did not ask, and the numbers 16 to 21 are left out: the six areas of that group would
  fill them.
- So mode 8 asks for these two areas itself and sends pictures, packed both ways in turn: 32 bits (as this CIC does) and 16 bits (as
  that F30 needs). The test card's large number says which one is on show. Without an answer it takes the numbers 16 and 19.

Checked on a PC on 26 December 2026, without a car:

- **BMW's own CIC program sends these pictures.** In an emulated CIC, the plugin's code ran inside the real HmiMain (the F30's version,
  1123S), on its own thread, with an emulated head-up display on the MOST side that took every message. Whole pictures arrived in
  both kinds (32 bits: 16 pictures in 1664 pieces, all unpacked without an error). The session, the speed and the picture were
  stand-ins, and what lies behind the CIC's gateway (the MOST bus, the cluster) was not there.
  It found a bug in mode 8: the numbers the cluster gives the new areas were not recognised, because HmiMain changes our own number
  on the way out. Fixed: with other numbers than the usual ones (26 and 20) the pictures now go to those.
- **The 32-bit packing is BMW's**: the packing function of this CIC's navigation, run on a PC, gave the same bytes for 16 of 16
  pictures. The 16-bit one gives the same bytes as nbtevo-hud-sport's own encoder.
- Owners' coding notes report BMW's junction views on the head-up display of a 2012 F30 with this CIC after coding
  `JUNCTION_VIEW_HUD`, but only partly working. We did not check that. **Do not code it for this plugin**: it is not needed, and
  owners report a blocked or crashing navigation.

Not known: whether the cluster of a CIC car draws these pictures, which way of packing it takes, and how fast the bus is. Set CarPlay to its dark appearance: black is transparent on
a windshield.

An earlier version tried the numbers in `22B` as places of the head-up display. That was wrong: in BMW's code they are the kind of
thing put into the frame (street 3, distance 5, unit 2, pictures 4, bar 6).

The virtual HUD takes the same commands and unpacks both kinds, but it is a model from measurements, not the cluster's firmware.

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
| mode | 1 colour test card, 2 whole picture, 3 map, 4 next-turn card, 5 these and 7 in turn, 6 looks once at BMW's navigation areas (dots every 40 units, red at multiples of 200, and the area's number), then as 7, 7 close-up around the own position, 8 real pictures, packed both ways in turn, 9 real pictures with 32 bits, 10 with 16 bits | 1 |
| white, red | the terminal's colour numbers, 0 to 19 | 7 8 |
| most | rectangles per picture, 16 to 400 | 120 |

On another car start with the test card: colours 0 to 19, five per row, starting top left.
It shows only while the car stands with a known GPS speed, and while neither BMW nor the phone guides.
Tested in one car only: at your own risk, parked, and only if you know how to restore your CIC.

## Help wanted

- Do other cars show the same colours and the same 76 lines?
- How many polygons does one area take, and how fast is the bus on a CIC?
- CIC with a factory HUD: what does mode 8 show (video)? The card "32", the card "16", or nothing?
- How does the cluster feed the HUD its picture on an F30?
- MOST traces of function block `0x82`, code review, testers with CIC and a factory HUD

Known flaws: filled shapes can come out hollow (see the arrow head above), yellow road shields can turn red.
Please post no BMW firmware, VINs or MFi files.

## Credits

Based on [FullBashes/bmw-cic-mmi](https://github.com/FullBashes/bmw-cic-mmi), whose turn arrows (`hud_arrow.h`) already
use this channel; also on published findings by Pedro98XX (commands that make and place areas), JayJay3071 (32-bit packing) and
nguyentoron (pictures on an F30's HUD, 16-bit packing). GPL-3.0, as the rest of `cpl/`.
