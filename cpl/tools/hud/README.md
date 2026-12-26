# CarPlay on the factory head-up display

The windshield display is a MOST device of its own (function block 0x82). It has no video input: HmiMain sends it drawing
orders. `src/plugin/hud_out.h` sends the same orders, on HmiMain's own thread, and only when BMW's navigation has nothing to show.

| File in `CPLSET/` | What it does | Seen on a windshield |
| --- | --- | --- |
| `arrows.on` | The phone's next turn (Apple Maps, Google Maps): arrow, distance, countdown bar, street name | An earlier version's arrow: yes. Distance, bar and street: no |
| `hudview.on` | CarPlay's picture, 250 x 116 points, only while the car stands and no guidance runs | No, only strokes and icons |

`hudview.on` holds one word: `32` or `16`, the packing of the colours, or `0` to try both in turn with a test card. Which one real
displays take is not known yet. Without the two files nothing is looked for, hooked or sent. Both are read at each Connect. A
stick without them takes them off the car.

A picture takes seconds to cross the bus, so this will never be video. Pictures that did not change are not sent again.

Supported: HmiMain `B1107-501-1123B` and `1123S`. The code is compared byte for byte first; with any other build it stays off.

## Test without a car

`python3 test_hud.py` runs this very code with a simulated phone and car and decodes what it sends (`vhud.py`): arrows,
pictures in both packings, a display that refuses, a session that ends, and the way back to a stick without the two files.
Needs g++ and Pillow. It does not prove that a real display draws the picture.

![First strokes of CarPlay's map on an F30, 25 December 2026, earlier version](windscreen-carplay.jpg)
