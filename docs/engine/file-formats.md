# File formats

The game reads its data from `STTNG.ZIP` on the CD (deflate, unpacked by `lib\dounzip`/`inflate`), plus the files installed next to `STTNG.OVL`. All integers are little-endian. This page lists every file type, what uses it, and where its byte layout is written down. Layouts that are already documented in [discully's tools](https://github.com/discully/afinalunity) (`FILES.md`, `ASTRO.md`, the `AFU/*.py` readers) are not repeated here; this page adds the engine-side facts.

## Game logic and world data

| File | Layout | Loaded by | Doc |
|---|---|---|---|
| `o_WWSSNN.bst` | OBJECT record tree | `loader_read_object_header` | [world-database.md](world-database.md#objects), [script-vm.md](script-vm.md) |
| `p_WWSSNN.bst` | PhaserData: STUN / GTP / KILL entry lists for an object | `loader_load_phaser_file` | [script-vm.md](script-vm.md#phaser-lists) |
| `t_WWSSNN.bst` | Terminal display text | | discully `Terminal.py` |
| `wWWcNNN.bst` | One conversation | `converse` module | [conversations.md](conversations.md) |
| `w_WWcon.bst` | Conversation index for a world | | `World.worldList` |
| `w_WWscrn.bst` | Screen index for a world | | `World.worldList` |
| `w_WWstrt.bst` | Startup action per screen (45 bytes each) | | [world-database.md](world-database.md#screen-startup-records) |
| `wWWSSobj.bst` | Object name and description list per screen | | `World.worldObj` |
| `worlname.bst` | World id list | | `World.worldList` |
| `slWW.scr` | Per-world screen list: background, polygon file, entrances | | [world-database.md](world-database.md#screens) |
| `stWWSS.scr` | Walk polygons / regions for one screen | | [world-database.md](world-database.md#walk-polygons) |
| `sbWWSS.scr` | Screen background image | | discully `Background.py` |
| `wWWa000.dat` | Advice (crew hints) for a world | | [world-database.md](world-database.md#advice) |
| `trigger.dat` | Global trigger table | `trigger_load_dat` | [script-vm.md](script-vm.md#6-triggers) |
| `levelN.dat` | Per-alert-level power settings, 35 × u32 | engineering | [engineering.md](engineering.md#alert-levels) |

The `.bst` record encoding (16-bit tags `0x11TT`, then a length) is in [`sttng_ovl_internals.md` §2.1](../sttng_ovl_internals.md#21-record-encoding-loadercpp).

## Ship, galaxy and computer

| File | Layout | Doc |
|---|---|---|
| `astro.db`, `astromap.db` | Sectors, systems, bodies, stations | [astro-and-computer.md](astro-and-computer.md), discully's `ASTRO.md` |
| `ast_stat.dat` | Initial astrogation state | `AstroState.py` |
| `computer.db` | Library entries (text, images, astro links) | [astro-and-computer.md](astro-and-computer.md#computer-library) |
| `compstat` | Initial computer state (which entries are unlocked) | `Computer.readCompstat` |
| `SAVEGAME.n` | 9 blocks | [save-games.md](save-games.md) |

## Space combat

| File | Layout | Doc |
|---|---|---|
| `<class>.3dv`, `.3dr`, `.pc1`–`.pc6` | 3D meshes | [3d-assets.md](3d-assets.md) |
| `<class>.mtl`, `.mtr`, `.dmg` | Material lists | [3d-assets.md](3d-assets.md#materials) |
| `*.img` | GIF textures | [3d-assets.md](3d-assets.md#textures) |
| `*.lbm` | IFF PBM textures | [3d-assets.md](3d-assets.md#textures) |
| `<class>.bin`, `tybak.bin` … | TACTICS AI scripts | [space-combat.md](space-combat.md#tactics-ai) |

## Graphics, sound and video

| File | What | Notes |
|---|---|---|
| `.spr` / `.spt` | Sprites (with embedded animation scripts and sound) | discully `Sprite.py`; `sprites.lst` maps sprite ids to names |
| `.mrg` | Multi-image resource (menu and window graphics) | discully `Menu.py`; `dialog.mrg` holds every window frame ([ui-windows.md](ui-windows.md#frames)) |
| `.pic`, `.rm`, `.ast` | Full-screen images | `.pic` and `.rm` share a format; `compute1.pic` is really `.mrg` |
| `.fon` | Bitmap fonts | discully `Font.py` |
| `.pal` | 256-colour palette (`standard.pal`) | |
| `cursor.dat`, `waitcurs.dat` | Mouse cursors | |
| `icon.map` | Object id → talking-head icon | Parsed by `newwins_icon_map` with `dialog.mrg` |
| `movie.map`, `phaser.map` | Object id → movie / phaser animation | |
| `.fvf` | Video, played at 15 fps | discully `Video.py` |
| `.vac` | Voice (8-bit PCM) | Naming: see [conversations.md](conversations.md#6-voice-files) |
| `.mac` | Sound effects | |
| `.rac` | Ambient loops | |

## Engine-specific notes

- **Resource lookup is by name, case-insensitive.** Combat class names in the data are capitalised and the compare strings are lower case [inf, see `sttng_ovl_internals.md` §3.3].
- **Optional files.** The speech bubble plays its `.vac` only if the file exists and sound is on; a missing voice is silent, not an error [dec `TalkWindow::TalkWindow`].
- **Fatal files.** A missing `trigger.dat`, combat world (0x10 not in the logic data) or default debris model (`DAMAGE.pcn`) stops the game with a message.
