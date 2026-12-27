# The numbers that are left

Written by `tools/src/number_review.py --write`. It finds every number of 3 or more in the game code's executable lines
and gives the reason why it is not a name. `--list CLASS` prints a class line by line. The classes come from rules that read
the code around a number, so a single number may sit in a neighbour's class; the last table was read by hand.

No `case` label is a plain number.

| Class | Numbers | Why it stays |
|---|---:|---|
| ? | 8195 | **not explained** |
| geometry | 811 | one screen position, size or gap inside a picture that is drawn in one place |
| source line | 773 | the original's own `__LINE__`, passed to its allocator and error messages; the compiled code needs the exact value |
| colour/bits | 504 | shifts and masks: a byte, a word or a colour of 0 to 255 |
| array size | 371 | the size in a declaration; the comment of the array says what it holds |
| index | 338 | a fixed place in an array: corners of a box, parts of a matrix, letters of a word |
| float factor | 335 | a factor of a formula, used once |
| percent | 306 | a percentage, or 100 to make one |
| file format | 225 | the ZIP and deflate formats, written as in Info-ZIP's sources |
| random range | 172 | the range of a random number, used once |
| by hand | 133 | looked at one by one, see below |
| time | 129 | `SECONDS(n)` and `SECOND_PART(n)`: the macro says what the number is |
| named macro | 62 | the argument of a macro whose name says what the number is |
| fraction | 49 | a small multiple or fraction in a sum |
| loop | 40 | a short loop over the items named in its body |
| size check | 33 | compile-time checks that a struct has its original size |
| array count | 23 | how many items an array written out in the code has |
| digits | 20 | splits a number into decimal digits |
| degrees | 15 | degrees |
| screen place | 12 | where one window opens |
| offset from a name | 9 | the next items after a named one |
| star digit | 8 | the digit of a star class, as in F5 |
| string length | 7 | how many letters are compared; the text stands beside it |
| number base | 3 | decimal |
| **total** | **12573** | |

## Looked at one by one

| File | Code | What the number is |
|---|---|---|
| astro/astgrid.cpp | `edge_index * 4 + 3]` | the third point of each group of four outline points |
| astro/astgrid.cpp | `) * 2 + 4);` | two end points for every grid line of a face, plus its four corners |
| astro/astro.cpp | `ADD_DISPLAY_FILTER(` | the original's own `__LINE__` |
| astro/astro.cpp | `(size_t)TITLE_BYTES` | the original's own `__LINE__` |
| astro/astro.cpp | `hours_per_year = 365` | days in a year and hours in a day |
| astro/astro.cpp | `text + 5` | free room later in the text buffer: the number is written there and then appended |
| astro/astro.cpp | `text + 8` | the same, farther on |
| astro/astro.cpp | `box->w =` | the width of the picture of that star class or body, which the `case` names |
| astro/astro.cpp | `box->h =` | the height of the same picture |
| astro/astro.cpp | `if (roll == 3)` | one chance in four, of a roll of 0 to 3 |
| astro/astromap.cpp | `palette, 128, 128)` | colours of the picture itself: 128 of them, from 128 |
| astro/encountr.cpp | `trigger + 0x25) = 1` | a padding byte of the trigger that the original sets; nothing reads it |
| astro/fractal.cpp | `step = 3;` | the slope of the ground is measured over three pixels |
| astro/fractal.cpp | `((band << 3) + 4)` | the middle colour of a band of eight |
| astro/fractal.cpp | `cloud += 0x20;` | one of eight steps of cloud, rounded up by chance |
| astro/universe.cpp | `return 3;` | the rarest of the four rolls, 0 to 3 |
| astro/universe.cpp | `zone = seed /` | how much of the position seed makes one zone at a star of that class |
| astro/warp.cpp | `12 - whole_warp` | part of the formula for speeds between two whole warps |
| astro/warp.cpp | `(rate * minutes + 30) / 60` | minutes to hours, rounded |
| astro/warp.cpp | `(rate * seconds + 1800) / 3600` | seconds to hours, rounded |
| bridge/holodeck.cpp | `cpputils_delay(3` | tenths of a second |
| bridge/transprm.cpp | `!= 0xff00)` | a slip of the original: a value that the mask never leaves (see the comment there) |
| engineer/ai.cpp | `condition = 50 -` | a ship's condition: 0 to 100, half from its damage and half from its power |
| engineer/ai.cpp | `(3 - i) * SECONDS(5)` | the ships warp out five seconds apart, the last one first |
| engineer/damage.cpp | `damage_capacity - 5` | a shield unit within five points of being wrecked |
| engineer/damage.cpp | `roll < 25)` | percent |
| engineer/damage.cpp | `roll < 50` | percent |
| engineer/damage.cpp | `roll < 75)` | percent |
| engineer/damage.cpp | `roll > 75)` | percent |
| engineer/gl.cpp | `if (life_support_percent >` | the computer warns when life support passes 50, 25 and 0 percent: the bands around them |
| engineer/mech.cpp | `if ((countdown_seconds <` | the countdown is spoken at 15, 10 and 5 seconds: the bands around them |
| lib/dounzip.cpp | `_hdr_sig[5]` | the letters PK and two numbers mark each record of a ZIP file |
| lib/dounzip.cpp | `end_central_sig[5]` | the same |
| lib/sounds_opt.cpp | `(char *)sample + 0x8c` | the file name in the Mac build's sample, whose struct is not reconstructed |
| lib/util.cpp | `gauge->value = 10` | tenths: the gauge is full |
| lib/win.cpp | `resize_handle + 0x10000` | one column further: a place is column << 16, row |
| main/sttng.cpp | `resmgr_background_read(200` | timer ticks for each piece of the legal screen that is read |
| movement/phasanim.cpp | `if (length >` | pixels: a longer beam is drawn with more points |
| movement/phasanim.cpp | `sample_count =` | points of a beam of that length |
| newobj/converse.cpp | `idle = 3;` | the idle animation that the flag SCRIPT_IDLE_IS_3 names |
| newobj/diff.cpp | `object->sprite + 0x` | the Mac build's Sprite, whose struct is not reconstructed |
| newobj/diff.cpp | `g_sprite_window + 0x14` | the Mac build's window, whose struct is not reconstructed |
| space/flight.cpp | `nacelle1 * 30 +` | how far a ship can warp: the weights of its nacelles, engines and reactors |
| space/menu.cpp | `sleep(3` | seconds |
| space/shields.cpp | `g_palette[0].` | the dark red that the screen's background flashes when a shield is hit |
| space/texture.cpp | `track[i + 3]` | the end of the heading line: its second point's row |

## Lines

Every number by file and class.

| File | ? | array count | array size | by hand | colour/bits | degrees | digits | file format | float factor | fraction | geometry | index | loop | named macro | number base | offset from a name | percent | random range | screen place | size check | source line | star digit | string length | time |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 3d/sttng3d.cpp |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5 |  |  |  |
| astro/astgrid.cpp | 1 | 1 | 6 | 7 |  |  |  |  | 1 | 1 | 8 | 39 | 1 |  |  |  |  | 2 |  |  | 5 |  |  |  |
| astro/astro.cpp | 216 | 2 | 23 | 40 | 3 |  | 4 |  | 4 | 2 | 112 | 50 | 4 | 1 |  |  | 5 | 6 |  |  | 45 |  |  |  |
| astro/astromap.cpp | 23 |  | 1 | 2 |  | 12 |  |  |  |  | 36 | 2 | 1 |  |  |  | 2 | 2 |  |  | 10 |  |  |  |
| astro/aststruc.cpp |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1 |  |  |  |
| astro/computer.cpp | 283 |  | 4 |  | 9 |  |  |  |  | 1 | 38 |  |  |  |  |  | 2 | 2 |  |  | 15 |  |  |  |
| astro/encountr.cpp | 84 |  | 3 | 1 | 2 |  |  |  |  |  |  | 1 |  | 2 |  |  | 2 | 1 |  |  | 1 |  |  |  |
| astro/fractal.cpp | 3164 |  | 4 | 8 | 212 |  |  |  | 136 | 22 | 20 | 22 |  |  |  |  | 33 | 39 |  |  | 6 |  |  |  |
| astro/universe.cpp | 320 |  | 5 | 5 | 11 |  | 2 |  |  |  | 4 | 7 |  |  |  |  | 38 | 13 |  |  | 4 | 8 |  |  |
| astro/univrtns.cpp |  |  | 1 |  |  |  | 10 |  |  |  |  |  |  | 12 | 1 |  | 1 |  |  |  | 5 |  |  |  |
| astro/warp.cpp | 160 |  |  | 5 | 2 |  |  |  | 12 |  |  | 9 |  | 3 |  |  | 6 |  |  |  |  |  |  |  |
| bridge/bridge.cpp | 79 | 1 | 9 |  |  |  |  |  |  |  | 8 | 3 |  |  |  |  | 2 | 10 | 7 |  | 34 |  |  |  |
| bridge/energize.cpp | 24 |  | 2 |  |  |  |  |  |  |  | 1 | 2 |  |  |  |  |  | 2 |  | 2 | 5 |  |  |  |
| bridge/holodeck.cpp |  |  | 1 | 1 |  |  |  |  |  |  | 2 |  |  |  |  |  |  |  |  |  | 5 |  |  |  |
| bridge/sensor.cpp |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 3 |  |  |  |
| bridge/speeches.cpp |  |  | 7 |  |  |  |  |  |  |  | 2 |  |  |  |  |  |  |  | 1 |  | 3 |  |  |  |
| bridge/transprm.cpp | 157 |  | 7 | 1 | 1 |  |  |  |  | 1 | 64 | 33 |  |  |  |  | 2 |  |  |  | 30 |  |  | 1 |
| bridge/viewscr.cpp |  |  | 1 |  |  |  |  |  |  |  | 14 |  |  |  |  |  |  |  |  |  | 4 |  |  |  |
| engineer/ai.cpp | 85 |  | 2 | 3 | 3 |  |  |  | 3 | 2 |  | 11 |  |  |  |  | 7 | 2 |  |  | 3 |  |  | 14 |
| engineer/audio.cpp | 21 |  | 1 |  |  |  |  |  |  |  |  | 3 |  |  |  |  |  |  |  |  | 4 |  |  | 21 |
| engineer/damage.cpp |  |  | 5 | 6 | 3 |  |  |  | 6 |  |  |  |  | 6 |  |  | 8 | 10 |  |  | 3 |  |  | 2 |
| engineer/gl.cpp | 604 |  | 3 | 5 | 6 |  |  |  | 4 | 1 | 34 | 1 |  |  |  |  | 56 |  |  |  | 13 |  |  | 12 |
| engineer/mech.cpp | 777 |  | 2 | 6 | 4 |  |  |  | 4 |  | 4 | 5 |  |  |  |  | 10 |  |  |  | 12 |  |  | 4 |
| engineer/units.cpp |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8 |  |  |  | 3 |  |  | 1 |
| lib/cpputils.cpp | 22 |  | 1 |  |  |  |  |  |  |  | 17 | 1 |  |  |  |  |  |  |  |  |  |  |  |  |
| lib/cpputils_opt.cpp |  |  | 2 |  | 4 |  | 1 |  |  |  |  | 1 |  |  |  |  |  |  |  |  | 2 |  |  |  |
| lib/dounzip.cpp |  |  | 1 | 7 | 1 |  |  | 23 |  |  |  |  | 1 |  |  |  | 2 | 1 |  |  | 10 |  |  |  |
| lib/inflate.cpp |  |  |  |  |  |  |  | 202 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| lib/lists.cpp |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5 | 5 |  |  |  |
| lib/movie.cpp | 2 |  | 2 |  |  |  |  |  |  |  | 4 |  |  | 14 |  |  |  |  |  |  | 6 |  |  |  |
| lib/newwins.cpp | 48 |  | 7 |  |  |  |  |  |  |  | 43 | 1 |  |  |  |  | 4 |  |  |  | 29 |  |  |  |
| lib/resmgr.cpp |  |  | 1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 7 |  |  |  |
| lib/sounds.cpp |  |  | 1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| lib/sounds_opt.cpp | 61 |  | 20 | 1 |  |  |  |  |  |  |  |  |  |  |  |  | 1 |  |  | 1 | 17 |  |  |  |
| lib/sprite.cpp |  |  | 3 |  | 2 |  |  |  |  |  | 5 |  |  |  |  | 1 | 1 | 2 |  |  | 19 |  |  | 1 |
| lib/util.cpp | 27 |  | 1 | 2 | 20 |  |  |  | 2 |  | 3 | 2 |  |  |  |  | 1 |  |  |  | 1 |  |  | 7 |
| lib/util_opt.cpp |  |  | 3 |  |  |  |  |  |  |  | 1 | 1 |  |  |  |  |  |  |  |  |  |  |  |  |
| lib/win.cpp | 103 |  | 29 | 1 | 13 |  |  |  |  | 3 | 39 | 10 |  |  |  |  | 13 |  |  |  | 21 |  |  |  |
| main/adminmnu.cpp | 11 |  | 9 |  | 1 |  |  |  |  |  | 47 | 1 | 1 |  |  |  |  | 1 |  |  | 14 |  |  |  |
| main/config.cpp | 19 |  | 4 |  | 1 |  |  |  |  |  |  | 2 |  |  |  |  |  |  |  |  | 8 |  | 1 |  |
| main/shiploop.cpp |  |  |  |  | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2 |  |  |  |
| main/sttng.cpp |  |  |  | 2 |  |  |  |  |  |  |  |  |  |  |  |  | 2 |  |  |  | 5 |  |  |  |
| movement/phasanim.cpp |  |  |  | 7 |  |  |  |  |  |  | 3 |  | 1 |  |  |  |  |  |  |  | 4 |  |  |  |
| newobj/converse.cpp |  |  | 11 | 1 |  |  |  |  |  |  | 1 | 5 |  |  |  |  |  | 1 |  |  | 29 |  |  |  |
| newobj/diff.cpp |  |  | 6 | 9 | 2 |  |  |  |  |  |  | 4 |  |  |  |  | 1 |  |  | 6 | 13 |  |  |  |
| newobj/loader.cpp |  |  | 16 |  | 1 |  |  |  |  |  |  | 2 |  |  |  |  | 3 |  |  | 18 | 68 |  |  |  |
| newobj/object.cpp | 14 |  | 6 |  |  |  |  |  |  |  | 2 | 2 |  |  |  |  |  |  |  |  | 19 |  |  |  |
| newobj/result.cpp |  |  | 4 |  | 4 |  |  |  |  |  | 3 |  |  |  |  |  |  | 1 |  |  | 7 |  |  | 2 |
| newobj/screen.cpp | 2 |  | 3 |  | 1 |  | 1 |  |  |  |  | 2 |  |  |  |  |  | 5 |  |  | 12 |  |  |  |
| newobj/talk.cpp |  |  | 12 |  |  |  |  |  |  |  | 1 | 1 |  |  |  |  |  |  |  |  | 3 |  |  |  |
| newobj/trigger.cpp |  |  |  |  |  |  |  |  |  |  |  | 1 |  |  |  |  | 2 |  |  |  | 25 |  |  | 1 |
| objects/awaycurs.cpp | 151 |  | 12 |  | 161 |  |  |  |  |  | 12 | 2 |  |  |  |  | 2 | 1 |  |  | 6 |  | 3 |  |
| objects/awayteam.cpp | 48 |  | 20 |  |  | 3 |  |  | 2 | 1 | 121 | 9 | 1 | 16 | 1 |  | 9 | 1 |  |  | 32 |  |  | 1 |
| objects/regions.cpp |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4 |  |  |  |
| objects/tricord.cpp | 531 |  | 4 |  | 2 |  |  |  |  |  | 10 |  |  |  |  |  | 4 |  |  |  | 17 |  |  |  |
| space/anim.cpp |  |  |  |  | 1 |  |  |  | 1 |  | 3 |  |  |  |  | 7 | 2 |  |  |  | 17 |  |  | 1 |
| space/camera.cpp | 25 |  | 11 |  |  |  |  |  | 1 |  | 6 | 13 |  | 2 |  |  |  |  |  |  | 7 |  |  | 9 |
| space/exit.cpp |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5 |  |  |  |
| space/flight.cpp |  | 19 | 7 | 4 |  |  |  |  | 10 | 1 |  |  |  |  |  |  | 4 |  |  |  | 3 |  |  | 1 |
| space/fx.cpp | 1 |  | 16 |  | 2 |  | 1 |  |  |  | 10 | 3 |  | 2 |  |  | 1 | 4 |  | 1 | 29 |  |  | 8 |
| space/geoload.cpp | 59 |  | 15 |  | 6 |  |  |  |  |  | 6 | 11 | 1 |  |  |  | 3 |  |  |  | 24 |  |  | 3 |
| space/help.cpp | 7 |  | 8 |  | 4 |  |  |  |  |  | 59 | 3 |  |  |  |  |  | 8 |  |  | 2 |  |  | 10 |
| space/menu.cpp |  |  | 2 | 1 |  |  |  |  |  |  | 2 |  |  |  |  |  |  |  |  |  | 6 |  |  | 1 |
| space/scanner.cpp | 5 |  | 11 |  |  |  |  |  | 4 |  | 21 | 3 |  |  |  |  |  |  |  |  | 3 |  |  | 2 |
| space/shields.cpp |  |  |  | 3 |  |  |  |  |  |  |  |  |  |  |  |  |  | 1 |  |  | 1 |  |  |  |
| space/space.cpp |  |  | 2 |  |  |  |  |  |  |  |  | 2 |  |  |  |  | 2 |  |  |  | 18 |  |  |  |
| space/spcutil.cpp | 808 |  |  |  |  |  |  |  |  |  | 5 | 18 |  | 3 |  | 1 | 8 | 1 |  |  | 7 |  |  | 2 |
| space/stars.cpp |  |  | 2 |  |  |  |  |  |  |  |  |  |  |  | 1 |  |  | 2 |  |  | 2 |  |  |  |
| space/tactics.cpp |  |  | 2 |  | 1 |  |  |  |  |  |  | 12 |  |  |  |  | 2 |  |  |  | 14 |  |  |  |
| space/texture.cpp | 97 |  | 11 | 5 | 6 |  |  |  | 53 |  | 19 | 5 |  |  |  |  | 25 | 15 |  |  | 15 |  | 3 | 20 |
| space/weapons.cpp |  |  | 6 |  |  |  |  |  | 92 |  | 9 | 16 |  | 1 |  |  | 23 | 8 |  |  | 16 |  |  | 5 |
| tests/digest.cpp | 1 |  | 2 |  | 3 |  |  |  |  | 1 |  |  | 3 |  |  |  |  |  |  |  |  |  |  |  |
| tests/dos_save_test.cpp |  |  | 1 |  |  |  |  |  |  |  |  |  | 1 |  |  |  |  |  |  |  |  |  |  |  |
| tests/flight_test.cpp | 10 |  | 3 |  |  |  |  |  |  | 1 |  |  | 4 |  |  |  | 5 | 7 |  |  |  |  |  |  |
| tests/layout_test.cpp | 60 |  |  |  | 4 |  |  |  |  |  |  | 3 | 4 |  |  |  |  |  |  |  |  |  |  |  |
| tests/planets_test.cpp |  |  | 1 |  |  |  |  |  |  |  |  | 3 | 1 |  |  |  |  |  |  |  |  |  |  |  |
| tests/readers_test.cpp | 39 |  | 2 |  | 2 |  |  |  |  | 4 |  | 8 | 1 |  |  |  | 1 |  |  |  |  |  |  |  |
| tests/save_changes.cpp | 5 |  | 1 |  |  |  |  |  |  | 1 | 6 |  |  |  |  |  |  | 2 |  |  |  |  |  |  |
| tests/save_test.cpp |  |  |  |  |  |  |  |  |  |  |  | 1 | 3 |  |  |  |  |  |  |  |  |  |  |  |
| tests/ship_systems_test.cpp | 10 |  |  |  |  |  |  |  |  | 2 |  | 1 |  |  |  |  | 1 | 10 |  |  |  |  |  |  |
| tests/star_map_test.cpp | 14 |  |  |  |  |  | 1 |  |  | 5 |  |  | 3 |  |  |  |  | 2 |  |  |  |  |  |  |
| tests/test_platform.cpp | 5 |  | 1 |  | 2 |  |  |  |  |  |  |  | 2 |  |  |  |  |  |  |  |  |  |  |  |
| tests/tests_main.cpp | 1 |  |  |  |  |  |  |  |  |  |  |  | 1 |  |  |  |  |  |  |  |  |  |  |  |
| tests/text_test.cpp | 2 |  |  |  | 1 |  |  |  |  |  | 5 |  | 1 |  |  |  | 1 |  |  |  |  |  |  |  |
| tests/walk_test.cpp | 3 |  |  |  | 1 |  |  |  |  |  | 1 |  |  |  |  |  |  | 10 |  |  |  |  |  |  |
| tests/window_test.cpp | 6 |  | 2 |  |  |  |  |  |  |  |  | 1 | 5 |  |  |  | 1 |  | 4 |  |  |  |  |  |
