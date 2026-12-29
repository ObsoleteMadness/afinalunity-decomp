# The cutting-room floor

What is on the CD of *A Final Unity* but never used. The full lists, with every line of text, are in [cutting-room-floor-lists.md](cutting-room-floor-lists.md); cheats and the designers' cheat objects are in [cheats.md](engine/cheats.md).

| Kind | On the CD | Never used |
|---|---:|---:|
| Voice recordings (`.vac`) | 10,182 | 497 |
| Conversations (`w…c….bst`) | 182 | 19 never opened |
| Rooms of away missions | see below | 4 with a picture, 3 without |
| Battles | see below | 16 |
| Sound effects, ambience and music (`.mac`, `.rac`) | 172 | 32 |
| Sprites (`.spr`) | 666 | 37 |
| Movies (`.fvf`) | 27 | 0 |

## How this was found

[`tools/unused_assets.py`](../tools/unused_assets.py) follows the scripts from the start of the game: every trigger that is on, everything it wakes, every line that can then be said, every room that can be entered. A file counts as unused when nothing in that chain and no line of the program names it.

- The tool asks only whether something *could* happen. It ignores conditions, so more may be unused in practice than it says.
- It was checked against logs of whole playthroughs: of the 1,395 recordings, 227 objects and all sounds and sprites used there, none is called unused.
- It covers the English CD of version 1.01a.

**Two kinds of unused.** Some files are named by nothing at all. Others are named, but only by a script that never runs or by a table entry that nothing reads. A raw search for the names in `STTNG.OVL`, in the source and in every data file, and for the numbers of sprites, sounds, rooms and battles in all scripts, gives [data]:

| Kind | Named by nothing | Only in a list or table that nothing reads | Only in scripts that never run |
|---|---:|---:|---:|
| Recordings | 20 | 6 | 471 |
| Sounds and music | 6 | 8 | 18 |
| Sprites | 4 | 6 | 27 |
| Rooms with a picture | | 3 | 1 |
| Battles | 9 | | 7 |

Of the 471 recordings, 325 belong to a part of a conversation that nothing leads to, 73 to a line that is switched off and that nothing switches on, and 73 to a thing that never appears. The 27 sprites belong to things that are switched off or in rooms that nobody enters; a few running scripts do change such a thing (`020a1a`, `030815`, `030918`), but none of them makes it appear.

## Rooms

![Four rooms that are never entered](images/unused-rooms.jpg)

| Room | World | Picture | What it is |
|---|---|---|---|
| `030a` (top left) | Morassia | `sb003010.scr` | The room of the Morassia Preserve's utilities, with a map of its habitats. The game has the same picture as room `0310`, which can be entered; `030a` itself holds only the flags for the team's remarks. |
| `0409` (top right) | Mertens Station | `sb004009.scr` | A control room with a view into the reactor hall. It holds only the mission's flags. |
| `0508` (bottom left) | Frigis | `sb005008.scr` | The right-hand continuation of room `0509`, where Aelont lies in stasis: the railing runs on [inf]. It is called `* Advise` and holds only the mission's flags. Only the genie of the magic rock (below) would go there. |
| `050c` (bottom right) | Frigis | `sb005012.scr` | A wall of 22 stone buttons, `Touchpad`. All the buttons and their sounds (`pad1-in.mac` to `pad22-in.mac`) are there, but nothing leads to it. |

Rooms `0202`, `0215` and `050b` are listed in their worlds' files, but their pictures are missing from the CD. Room `050b` has objects for a doorway, a transporter pad and a touchpad.

Two worlds are gone but for traces: an "old test world" 1 (`5f0304`) and a world 8 (`5f0358`).

**Developers' shortcuts.** Three objects would take the team anywhere: the `magic rock` (`050115`), whose genie offers "Paramount's magic kingdom"; the `Power Chair` (`040109`): "Ha ha! Now that I control the Power Chair, I can go anywhere I like!"; and the `magic wand` (`060101`). A `Magic Wand` (`02013b`) stands for Allanor.

## Battles

These battles of world 0x10 are never started. `w05fc035` is the designers' menu of battles, which nothing opens.

| Battle | Against | Named by |
|---|---|---|
| `01` | Chodak, Romulan, probe, Ferengi, starbase and shuttle at once | nothing (a test) |
| `02`, `03`, `04` | Klingon; Romulan; probe | nothing (tests) |
| `06` | nobody | nothing (a test) |
| `07` | Chodak, Romulan, Klingon, Garidian and probe at once | nothing (a test) |
| `20`, `21` | Romulan | nothing |
| `22` | three Romulans | the random encounter 2 (`5f03d0`), which the program never picks; two answers in `w05fc032` that are switched off; and the menu |
| `28` | Romulan | the menu |
| `31`, `32` | Ferengi | the menu |
| `42` | Garidian | the menu |
| `44` | probe | the menu |
| `45` | Klingon, with a "first shot" flag | the menu |
| `52` | the cube of the [hidden ship](engine/cheats.md) ("Mother") and a Klingon | nothing |

## Conversations

- **An early visit to Frigis** (`w005c007`, 87 lines). Chancellor Laraq receives the team: "Thank you for allowing us to beam down." The lists have its 11 recordings.
- **The genie, the Power Chair and the battle menu** (`w005c006`, `w004c003`, `w05fc035`): see above.
- **"I don't have any coordinates to enter."** (`w004c017`), once for each member of the crew.
- **A hail in battle** (`w010c002`), three lines: Picard asks a ship to identify itself, and a "Daimon" about their business.
- Two single lines on the Unity Device: Brodnack's "I thought we had an agreement?" (`w006c011`) and Pentara's "Can you use the artifact to bring us across, Picard?" (`w006c022`).

In 96 further conversations some of the lines can never be said.

## Voices

497 recordings are never heard. Most belong to lines that can't be chosen. The interesting groups:

- **"Klingon destroyed."** (Worf, `fe04044b.vac`). The program's list of battle reports has an empty entry where this belongs, so Worf reports every destroyed ship but a Klingon.
- **Six battle reports** that the program lists but never plays, among them "We are under attack." and "They are raising their shields."
- **Nine more reports by Riker and Worf** that not even the program's list has, such as "The ship is drifting."
- **Ten warnings of the computer** about antimatter clouds, quasaroids, vortices, ion storms and black holes as a destination, about a failing computer core, and two for the transporter.
- **The dead crewman on Mertens Station** (`040803`). All nine of the crew comment on him; Worf says "Heghpu' batlh. He died at his post, like a warrior." He never appears.
- **The blocked stairs on Allanor** (`020115`) and a gun that has been switched off (`020a15`), each with a remark by all nine of the crew.

What the 20 recordings say that no text on the CD goes with was written down by a speech recogniser, so single words may be wrong.

## Music, ambience and sound effects

All pieces of music that play on arrival, all room ambience and all movies are used, except:

- **`credit.rac`**: named for the credits, but the program plays `theme.rac` there.
- **Hums of ships in battle:** `c_ambsnd`, `f_ambsnd`, `k_ambsnd`, `p_ambsnd`, `r_ambsnd` and `s_ambsnd.mac` (Chodak, Ferengi, Klingon, probe, Romulan and Garidian, shuttle). The program still has their name, `__AMBSND.MAC` with a place for the ship's letter (pointer at 0x168088), and its table of ships marks who has one, but no code reads either [asm].
- **Weapons:** `disruptr.mac`, `fdisrupt.mac`; **shields:** `sheldht1.mac`, `shieldht.mac`.
- **`redalert.mac`** has a sound number for scripts (553) and one for battles, but neither is ever used. `rodprog.mac` (552) likewise.
- **`beep12.mac`**, and 18 of the 22 sounds of the touchpad.

## Pictures

![Six views that are never on the viewscreen](images/unused-views.jpg)

**The bridge's viewscreen** never shows a Klingon ship (`vwklingn.spr`), a Romulan warbird (`vwstromu.spr`), a Chodak ship (`vwchodak.spr`), a relay station whole (`vwrelay.spr`) or damaged (`vwrebrok.spr`), or this second picture of a speaker with half a mask (`viewpin2.spr`).

![Gate, hologram, lightning and steam](images/unused-sprites.jpg)

**In rooms:** an open gate of the Morassia arena (`w3s9gat8.spr`), the reflection of the hologram on Mertens Station (`w4s5holo.spr`), a scene with lightning on Frigis (`w5s3ulit.spr`) and steam (`w3s2stem.spr`), a vine (`vine.spr`) and the water of two habitats (`w3s8lwat.spr`, `w3s8rwat.spr`). The other sprites are foreground masks that stay switched off, and four early battle effects (`3dboom`, `3dphaser`, `3dphoton`, `3dshield`).

**Missing:** `sprite.lst` names 204 more sprites that are not on the CD, many of them for worlds 8 and 9.

**Textures:** `dprybcki`, `dpryhfrn`, `dpryhsid`, `dpurple`, `dspar` and `hjunedge.img` are drafts of ship textures that no model uses. `list` is the developers' own list of the files that went into the archive with the hidden ship. Seven more texture files hold private photographs, one of them three times. They are not on the hidden ship either, and are not reproduced here.

**Others:** `credit.txt` is an older list of credits (the game shows `credit1.txt`), and `nowarp.bin` and `warbird.bin` are tactics that no ship uses.

## Things

183 objects with a name, a description or a script never appear. Many are cheats, triggers and doorways that were replaced. Things that a player might have met: a second quarantine shelter (`030906`), an energy map of the Preserve (`031002`), a piece of a second pyramid (`05020e`) and a broken musical instrument (`050635`).
