# The world database

The game world is a tree: **worlds** contain **screens**, and screens contain **objects**. Everything is keyed by the object id `0xWWSSNN` ([README](README.md#object-ids)). Static data comes from the files below. Changes made during play are kept as "diffs" in the save game ([save-games.md](save-games.md)).

## Worlds

`worlname.bst` lists the world ids. Each world has the per-world files `slWW.scr`, `w_WWscrn.bst`, `w_WWcon.bst`, `w_WWstrt.bst` and `wWWa000.dat`.

| Id | World |
|---|---|
| 0x02 | Allanor (Brinus Zeta III, "Admin World") |
| 0x03 | Morassia (Euterpe Epsilon II, "Zoo World") |
| 0x04 | Mertens Orbital Station (Cymkoe IV, "Lab") |
| 0x05 / 0x08 | Frigis (Shonoisho Epsilon VI) and its second part |
| 0x06 | Unity Device |
| 0x07 | Horst III |
| 0x10 | Combat world: one screen per battle ([space-combat.md](space-combat.md)) |
| 0x5f | USS Enterprise |

`w_WWscrn.bst` and `w_WWcon.bst` use the same list layout: `{u16 id; u16 id again; u16 0; char comment[21]}` repeated. They give a name to each screen and each conversation number [data, `World.worldList`].

## Screens

`slWW.scr` starts with `u16 n`, then `n × {u32 screen_id; u32 offset}`, then `u32 0xFF` and `u32 eof`. At each offset [data, `World.worldSlScr`]:

```
u8 len; char background[len]     ; e.g. "sb0401.scr"
u8 len; char polygons[len]       ; e.g. "st0401.scr"
u8 n_entrances
n × { u8 entrance_id; u8 mark (always 1, not read); 4 × {u16 x, u16 y} }   ; quad the actor walks in through
```

One known data quirk: in world 2, screen 11, the mark is 0x8d and the number of the entrance is not its index; a reader must step back one byte.

### Walk polygons

`stWWSS.scr` holds the regions of a screen: `u16 n`, then `n × {u32 id; u32 offset}`, `u32 0xFF`, `u32 eof`, then the regions. In some files more bytes follow the last region (up to 262); nothing reads them. Each region is:

```
u8 type             ; 0 closed, 1 open, 4 the background: one in nearly every screen (3 occurs once)
u8 search_depth; u8 0   ; 0 in the files, search_depth is used while a way is looked for
u8 n_vertices
n × { u16 x; u16 y; u16 distance }   ; the actor's size: 0x100 = full
u8 n; n × {u8, u8}                   ; the neighbours: {region id, number of the shared edge}
```

The search for a way (`awaycurs_search_regions`) follows the neighbours. In all 74 files with their 1,366 links each names a region and an edge that exist [data].

Objects refer to a region by `region_id`. Region states can change at run time and are saved in the "screen regions" save block.

### Screen startup records

`w_WWstrt.bst` has one 45-byte record per screen, in screen order. It is run when the screen is entered [data, `World.worldStrt`; scummvm `startupScreen`]:

| Offset | Field |
|---|---|
| 0x00 | u16 advice id |
| 0x02 | u16 advice timer |
| 0x04 | u8: the team may not walk; u8: the ship can be called (the combadge). 0xff leaves it as it is |
| 0x06 | u16 screen id (equals the record index) |
| 0x08 | object id (4 bytes): target |
| 0x0c | u8 action type: index into USE, GET, LOOK, GET, WALK, TALK, USE |
| 0x0d | object id: who |
| 0x11 | object id: other |
| 0x15 | u16 0xffff, u16 0xffff |
| 0x19 | u8: the room takes no clicks (0xff: as it is) |
| 0x1a | 19 bytes, always 0, not read |

If the target is set, entering the screen performs that action on it, as if the player had done so. Objects that deactivate themselves in that list therefore run only once.

## Objects

Each `o_WWSSNN.bst` starts with an OBJECT header record (tag 0x1100, length 0x128). Then come the object's lists: descriptions, USE, GET, LOOK and TIMER entries. Offsets below are from the end of the 4-byte tag/length [scummvm `Object::loadObject`, offsets computed from it]:

| Offset | Size | Field |
|---|---|---|
| 0x00 | 4 | id: index, screen, world, unused |
| 0x04 | 1 | current screen (objects can move between screens) |
| 0x05 | 1 | current world |
| 0x06 | 2+2 | width, height (hotspot size) |
| 0x0a | 3×2 | x, y, z on the screen |
| 0x10 | 3×2 | universe x, y, z (galaxy position, for ships, planets and triggers) |
| 0x16 | 2 | layer (draw-order bias) |
| 0x18 | 2 | animation index |
| 0x1a | 2 | sprite id (0xffff / 0xfffe: none) |
| 0x1c | 4 | region id |
| 0x20 | 1 | flags: 0x01 WALK, 0x02 USE, 0x04 TALK, 0x08 GET, 0x10 LOOK, 0x20 ACTIVE, 0x40 INVENTORY, 0x80 STUNNED |
| 0x21 | 1 | state (tested by conditions, set by ALTER) |
| 0x22 | 3 | number of USE, GET, LOOK entries |
| 0x25 | 1 | 0, not used |
| 0x26 | 1 | walk type |
| 0x27 | 1 | number of descriptions |
| 0x28 | 20 | name |
| 0x3c | 24 | five list pointers (unused on disk); the transition object id sits in the first |
| 0x54 | 2 | skills (4 hex digits, one per skill; see [script-vm.md](script-vm.md#3-conditions)) |
| 0x56 | 2 | timer in seconds (0 or 0xffff: none) |
| 0x58 | 100 | talk string ([conversations.md](conversations.md#5-talk-strings)) |
| 0xbc | 8 | 0, 0, then the constant `00 00 09 00`; not read |
| 0xc4 | 4+4+2 | voice id, voice group, voice subgroup |
| 0xce | 1+1 | cursor over an exit, exit flags (above 0: this is an exit) |
| 0xd0 | 2 | not used |
| 0xd2 | 2+84 | zero padding to 0x128 |

Only **active** objects (flag 0x20) are visible, can be clicked, run timers, or spawn in battles. Story scripts show and hide things by setting and clearing that flag with ALTER.

The **transition** id makes the object an exit: walking into it moves the away team to the target screen and entrance.

`wWWSSobj.bst` repeats, per screen, `{u16 index; object id; char name[30]; char description[260]}`. It is used for display names; the logic uses the `.bst` header [data].

### Transition and action squares

An object's walk type (`walk_type`, file byte after the list counts) is NORMAL 0, SCALED 1 (sized by the walk polygons), TRANSITION_SQUARE 2 or ACTION_SQUARE 3 (discully's `ObjectWalkType`). The data has 351 such squares, usually 1×1 objects named "TS-…" / "-AS for …-".

- **Transition object.** WALK (`object_perform_action` case 4) to an object whose transition field (+0x33) is set sends the walker to the transition object's x,y and queues a USE of the transition object for its arrival (`object_queue_delayed`, run by `Object::queue_op`) [dec]. This applies whoever walks: the Guardian's COMMAND WALK onto `060a0b 'Bad ending ts'` (its own transition) ends the game.
- **Action square.** When any walker ends a walk (`object_walk_done`), the walkable region under its feet is looked up (`awaycurs_depth_scale_at` mode 2: a type-1 polygon containing the point, otherwise any polygon within 10 px). The first active action square on the screen whose own x,y lies in that region (mode 1: type 1, otherwise type 0) is USEd with the walker as `who` [dec]. Exits work this way: Mertens screen 2's `-TS for doctor-` (420,260) and `-AS for exit-` (460,260) share region 17, so using the trapped woman across the shaft walks the team into the exit square and on to screen 3. An action square that is (re)activated while a walker already stands in its region fires at once (`Object::rebuild_presence`). The others follow when the SCREEN result asks for it (bit 0x40 of its entrance, `gather_first`): they walk towards the one who leads for a third of a second, and then the screen changes (`result_screen`) [dec].

## Advice

`wWWa000.dat` holds the crew's hint lines for a world, indexed by advice id and by crew member. A screen's startup record gives the advice id; the talk string `!N` asks for advice at level N ([conversations.md](conversations.md#5-talk-strings)). If there is none, the game falls back to bridge conversation `@95,34,42` [dec `talk_dispatch_line`]. discully `World.adviceDat` parses the text format.

## Triggers

`trigger.dat` is the global table of triggers. It is loaded into the trigger list (head at `0x2115a4`) at startup [dec `trigger_load_dat`]. Records are packed back to back; their size depends on the type:

| Offset | Field |
|---|---|
| 0x00 | u32 id |
| 0x04 | u8 payload size: 0 for every static trigger. Non-zero marks a dynamic trigger created at run time. |
| 0x05 | u8 dirty: set when the state changes, so the save game stores it |
| 0x06 | u8 on mission: 1 = ticks only during away missions, 0 = only aboard the ship |
| 0x07 | u8 unused |
| 0x08 | u32 type: 0 NORMAL (0x18 bytes), 1 TIMER (0x20), 2 PROXIMITY (0x28), 3 (0x1c) |
| 0x0c | object id: target, whose USE list runs when the trigger fires |
| 0x10 | u8 enabled |
| 0x11 | u8 type-specific (0xff or 5) |
| 0x12 | type-specific (below) |

| Type | Fields from 0x12 |
|---|---|
| NORMAL | u16 0xffff, u32 |
| TIMER | u16 0xffff, +0x14 u32 period in seconds, +0x18 u32 last fired, +0x1c u32 next fire time (clock units) |
| PROXIMITY | +0x12 3 × u16 fixed universe point, +0x18 u16 radius, +0x1a u16 0xffff, +0x1c object id `from`, +0x20 object id `to` (or -1: use the fixed point), +0x24 u8 "inside" flag, +0x25 u8, u16 0xffff |
| 3 | u16 0xffff, u32, u32 0 |

The run-time rules are in [script-vm.md § Triggers](script-vm.md#6-triggers). Scripts switch triggers on and off with the TRIGGER result.
