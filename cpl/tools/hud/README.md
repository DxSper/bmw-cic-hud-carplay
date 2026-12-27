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

## Navigation apps

The display draws what the app hands to iOS, which sends it to the car (iAP2 messages 0x5201 and 0x5202): kind of turn, distance, street.

| App | What reaches the car | Arrow |
| --- | --- | --- |
| Apple Maps | name, then up to 8 maneuvers, then distances about every second | Yes, in a car |
| Google Maps | the same | Yes, in a car |
| Waze up to 5.30 | one message: its name and "gives no maneuvers". Nothing more for the whole route | No. **Not a fault of the car's side, and nothing here can change it** |
| Waze beta of December 2026 | maneuvers, according to users of another car project ([1](https://github.com/robertnisipeanu/idrive-apps/issues/169)) | Should work without a change here. Not tried with a CIC |

Waze's silence was found by several projects on their own: in the app's code ([2](https://github.com/luka-dev/mib2q-carplay-rgi/issues/8)), in a car with
this CIC software ([3](https://github.com/wdijahah/bmw-cic-mmi/pull/36)) and in others ([4](https://github.com/serein-morii/DiPlay-CN/issues/21)). `cicplay.log` names the app and says
which kind it is: `navigation app "Waze": gives no maneuvers`. When such an app takes over, the last app's arrow goes at once.

Reading Waze's card off the CarPlay picture, as two projects for newer BMWs do, was left out: it only works while Waze is on the screen, and
a misread arrow is worse than none.

## Waze and the dark look

The car tells the phone "night" or "day" (Settings, "Dark mode"); each app draws its own map. Waze has a setting of its own (Waze, Settings, Map
display) and users of other cars report that it stays light while the rest of CarPlay is dark ([5](https://github.com/robertnisipeanu/idrive-apps/issues/368), [6](https://github.com/chefranov/mhi2-au37x-carplay/issues/90)).
To tell the two apart: at night, open Apple Maps. If it is dark and Waze is not, it is Waze.
Fixed on our side: the car is now asked for its light before the phone's session begins (once it was 2.5 s late), and a session no longer
starts with what the one before was told. `../test_dark_mode.py` tests what the phone is told, not what Waze does with it.

## Test without a car

`python3 test_hud.py` runs this very code with a simulated phone and car and decodes what it sends (`vhud.py`): arrows,
pictures in both packings, a display that refuses, a session that ends, and the way back to a stick without the two files.
Needs g++ and Pillow. It does not prove that a real display draws the picture.

![First strokes of CarPlay's map on an F30, 25 December 2026, earlier version](windscreen-carplay.jpg)
