# Away missions: regions, pathfinding, walking and phaser fire

How the away-team screen moves people and what it draws for a phaser shot. Code: `..\objects\awaycurs.cpp` (0x3d483–0x3fa61, pathfinding), `regions.cpp` (0x3fbb7–0x4015c), `awayteam.cpp` (0x36f51–0x3d42f, the screen and its UI), `..\movement\phasanim.cpp` (0x41d43–0x42ffe, the beam), and `Object::fire_phaser` (the shot itself). UI layout is in [ui.md](ui.md); data layout of regions is in [world-database.md](world-database.md#walk-polygons).

Evidence tags: [asm] [dec] [data] [inf] as in the [README](README.md#how-each-claim-is-known).

## 1. Regions (walk polygons)

`regions_load_screen(world, screen)` loads the screen's region file (`stWWSS.scr`, resource number `file + 0xf`) into `state+0xd4` and turns each region's file offset into a pointer [dec]. It also makes a small **runtime table** of one byte per region (`state+0xd8`, list of `{world, screen, count, type[count]}`), copied from the first byte of each region. That table is the live region type; ALTER/PATH results change it and the save game stores it ([save-games.md](save-games.md)). `regions_flag_ptr(id)` returns a pointer to that byte; `regions_enable` sets it to 1 (enable), `regions_disable` sets it to 0.

Region layout, as the code reads it [dec]:

```
u8  type            ; runtime copy: 1 = walkable, 0 = off (can be turned on)
u8  mark            ; scratch: 1 while the search is inside this region
u16 ...
u8  n               ; vertex count (high byte of the first int)
n × { i16 x; i16 y; i16 z }   ; z = scale at that vertex, 1/256 units
u8  m; m × { u8 neighbour_region_id; u8 edge }   ; "portals": edge k runs from vertex k to (k+1) mod n
```

The neighbour list is what [world-database.md](world-database.md#walk-polygons) called "unconfirmed neighbour links": each entry names the region on the other side of one polygon edge. Both regions list each other.

Helpers:

| Function | Does |
|---|---|
| `awaycurs_point_in_polygon` | Point in polygon, even-odd rule with an edge-crossing test |
| `awaycurs_find_region_at(x, y, mode)` | Finds the region under a point. Mode 0: a type-1 region that contains it. Mode 1: also a type-0 region. Mode 2: first a type-1 region, otherwise the nearest region within a 10-pixel box, searched in growing rings 1..10 |
| `awaycurs_depth_scale_at(mode, x, y, &id, &scale)` | The same lookup, also returning the region id and a **depth scale** |
| `awaycurs_region_depth` | The scale at (x, y): it takes the polygon as 3-D points (x, y, z), computes the plane normal (Newell's method) and evaluates the plane at the point. The result is clamped: above 300 it becomes 0x100 (full size), below 2 it becomes 2. This is how an actor shrinks as it walks away. [dec] |
| `awaycurs_snap_to_region_cell` | Pulls a point into a region: if the point is on a vertex it is kept, otherwise it tries offsets in growing squares up to 10 px until the point is inside. Prints "Didn't find region" |
| `awaycurs_dist_to_segment` | Closest point on a segment (clamped projection) and its distance |
| `awaycurs_segment_intersect` | Segment/segment intersection (returns -1,-1 for none) |

The cursor uses mode 0 to decide whether the pointer is over floor ([§5](#5-the-cursor-and-the-modes), mode WALK, second cursor frame).

## 2. Pathfinding

Entry: `Object::walk_to(object, &target_xy, on_arrival)` → `awaycurs_plan_path` (planner) → `Sprite::set_path` (store the path) [dec]. The path is a list of waypoints; the actor then follows it frame by frame.

### The planner `awaycurs_plan_path`

Inputs: the start (the actor's x,y), the destination, the actor. Output: up to ~64 waypoints, 16 bytes each: `{x, y, …, i16 heading_code at +8, i16 region at +0xc, i16 scale at +0xe}` [dec].

1. Clear the scratch mark of every region.
2. **Find the start region.** Prefer the actor's remembered region (`obj+0xac` → `Sprite::get_region`), then the object's own region field (`obj+0xc4`), else `awaycurs_find_region_at(x, y, 2)`. For a crew member (id below 0x10) the start region must be walkable (type 1); otherwise it searches again. Failure prints "No src region found".
3. **Find the destination region** with mode 0. If the click is outside every walkable region, `awaycurs_nearest_region_edge` moves the destination to the **nearest point on the boundary** of any walkable region (the minimum over every polygon edge, using the closest-point-on-segment helper) and re-finds the region.
4. Write the start point as waypoint 0, then run the **depth-first search over portals**, `awaycurs_search_regions(region, dest_region, depth, …)`:
   - If the current region is the destination region, add the destination point, measure the whole route (sum of straight segment lengths) and keep it if it is shorter than the best so far (`g_walk_whole_length`); a copy of the waypoint array is saved.
   - Otherwise it tries each portal in turn. The edge is marked (`mark` = depth+1) so a region is not re-entered on the same route. For a portal into a walkable neighbour it first tests whether the straight line from the last waypoint to the destination crosses that edge (`awaycurs_segment_intersect`). If it does not, it aims for the nearer end of the edge (the sum of the two leg lengths decides which end).
   - The crossing point is pulled inside the neighbour (`awaycurs_snap_to_region_cell`) and added as a waypoint. The search then recurses into the neighbour. The recursion stops at depth 10 (`< 0xb` in the ring loops) and unwinds by removing the waypoints it added.
   - While searching, it also keeps the route that **ends closest to the destination** (`g_walk_closest_length`) so that an unreachable target still gives a partial walk.
5. If a complete route was found (`g_walk_whole_count != 0`) it is used, otherwise the best partial one.

So the algorithm is not A*: it is an exhaustive walk over the portal graph keeping the shortest complete route, with the straight-line shortcut applied inside each region.

### Walking around objects

`awaycurs_avoid_walkers` inserts detours around **people who stand on the screen**: the away team and the scaled people of the room, except the walker, those without a sprite and those who walk themselves. Only somebody whose x-extent (centre ± half the width at `+0x3c`) contains the x of the point ahead counts, and only when the way there crosses their foot line (`y` = object y). The nearest one gets a waypoint beside them: x just outside the side that is nearer to that point, y one pixel above or below the feet, whichever is closer to it, and only if this place is inside a walkable region. That person is then done with, and the search goes on from the new waypoint until nobody is in the way. `awaycurs_path_append` adds the waypoints and gives each its heading code [asm].

### Heading codes

`awayteam_facing_for_step(x0, y0, x1, y1)` turns a segment into one of eight directions [asm/dec, table at 0x15978c]:

```
angle = atan((y1-y0)/(x1-x0)) in degrees, + 90 if dx > 0, + 270 if dx < 0   (dx = 0: 0 if up, 180 if down)
< 22 → 0   < 68 → 2   < 113 → 3   < 158 → 4   < 203 → 6   < 248 → 8   < 292 → 9   < 338 → 10   else 0
```

0 is up the screen, then clockwise: 0 up, 2 up-right, 3 right, 4 down-right, 6 down, 8 down-left, 9 left, 10 up-left. The walk animation is `heading_code + 0xc × …` through `Sprite::set_animation(object, path_slot*0xc + heading)`: each of the 12 slots per segment type holds a set of walk-cycle frames [inf from the call; see sprite anims in [file-formats.md](file-formats.md)].

### Following the path

`Sprite::set_path(object, n, waypoints, scaling)` stores a path record on the object (`obj+0xb0`): `{x, y of the sprite's origin, state=1, count, waypoint array, …}`. With scaling on, each waypoint's scale is looked up from its region (`awaycurs_depth_scale_at` mode 2); waypoint 0 keeps the actor's current scale. `Sprite::set_path_callback(object, 0, callback)` registers the arrival callback, `object_walk_done` for WALK actions, which fires **action squares** and transition objects ([world-database.md](world-database.md#transition-and-action-squares)).

The away loop (`away_mission_loop`) also restarts any queued walk: for each queued event of type 4 it calls the planner again, and ends the walk if the planner returns nothing.

`awayteam_draw_path` (debug) draws each waypoint-to-waypoint line in colour 0xA0.

### TALK and USE approach walks

When the player talks to an object and the actor is farther than 180 px (0xb4) away, `object_perform_action` case 5 walks the actor to a point beside the target (the target's own x ± its width, y + 2) and turns it to face the target. Case 6, the same action without the approach, skips the walk. USE of an item on a far object works through the condition's "how close" test ([script-vm.md](script-vm.md#3-conditions)) instead.

### What the story changes about the paths

The waypoints of a walk are worked out anew each time; the data files hold none. A script gives only the ends of a walk: the place of a COMMAND or ALTER result, the x and y of an action square ("AS-…") or a doorway ("TS-…"), and the places where the team arrives [data].

What scripts do change is **which regions may be walked on**. A PATH result ([script-vm.md](script-vm.md)) switches up to a few whole regions to type 1 (open) or type 0 (closed) by their ids, and the next search uses that [asm `result_path` 0xa45f0]. Nothing moves the corners of a region or changes its neighbours. The types are saved with the game.

There are 80 PATH results: 72 in object files, one in what phasers do to an object (`070103` rubble, which opens region 0x17), and 7 in conversations (`w002c001`, `w002c011`, `w005c013`, `w006c021`). Most belong to the floor tiles of the maze on Frigis (`050439`–`050449`, 49 of them). `050629` changes nothing, and `020a17`, `020c12`, `020c17`, `020e08`, `050a1a`, `060e01`, `060e04`, `060e05` and `060e16` name regions that their room does not have [data].

A PATH result has room for a fixed route of six points for its object. No script on the CD uses it, which hides a [bug](original-bugs.md) in the counting of its points.

## 3. Phaser fire in an away mission

A shot is a USE of the target with `other` = the phaser (0x7003). `object_perform_action` case 0 accepts it only if the phaser object is active (flag 0x40), the target is not crew (id above 0x10) and has PhaserData, and the shooter's own PhaserData has power of at least 1 and health above its stun level; otherwise it returns FAILPHASER (0x80000) [dec]. It then calls `Object::fire_phaser(shooter, target)`, runs the target's USE list, and applies the phaser's STUN, GTP and KILL lists depending on the selected power and accumulated damage ([script-vm.md](script-vm.md#phaser-lists)).

### What `Object::fire_phaser` does

1. **Aim.** The muzzle point is read from the shooter's sprite header (the "gun" hot-spot pair stored with the cursor hot-spot, `Sprite::get_hot_spot`), scaled by the sprite's current scale (`(v × scale + 0x80) >> 8`). The target point is the target's x and its **y minus half its height**. If the target has no sprite, the beam goes to its own coordinates.
2. **Facing.** The shooter turns to one of eight facings chosen from the target's side and height relative to its own x-extent (`local_48`: 5, 6, 7, 9, 10, 0, 2). It plays anim `facing + 0xc` (the "fire" set).
3. **Wait** until the sprite's animation has reached the firing frame (`Sprite::get_frame` against the sprite's frame, checking its busy bit).
4. **Sound.** A crew shooter plays `hphaser.rac` (sound effect id 534); anything else (creatures, enemies with a phaser) plays `c_phaser.mac` (id 550). Volume is the global SFX volume (`0x102ac4`).
5. **Draw the beam** (below), advancing every 6 clock units (≈ 1/50 s) until the animation ends.
6. Stop the sound when the animation is finished.

### The beam `phasanim`

Resource `phaser.anm` (loaded by `PhaserBeam::load_impact_images`) holds the **muzzle-flash frames**; its frame count is read from the file header (+4) and each frame is a sprite. The code draws the beam itself with line primitives (`screen_draw_line`) in the 256-colour palette:

- The beam is a polyline of **8, 16, 32 or 64 segments** depending on the Manhattan length |dx| + |dy|: up to 120 → 8, up to 240 → 16, up to 480 → 32, longer → 64 (`PhaserBeam::start`).
- Each point is on the straight line from muzzle to target; the animation then displaces the points sideways in a repeating **4-phase pattern** (`phase` 0–3 within each of 4 cycles, 16 frames in all; `PhaserBeam::draw`). Phases 0 and 2 draw a core line and, for every 4th point, a zig-zag tendril; phases 1 and 3 draw the core line and one tendril set.
- **Colours:** core line 0xCD, tendril lines 0xA7 and 0xA5, outer glow 0xA6 (palette indices of `STANDARD.PAL`). Points are offset perpendicular to the beam's dominant axis: in y when the beam is wider than it is tall, in x otherwise (the two offset words at +8 / +0xa of the animation record are (0,1) or (1,0)).
- The muzzle-flash frame index is `frame_count × (cycle × 4 + phase) / 16`. It is drawn at the shooter's muzzle with `screen_draw_scaled` (scaled 0x80, offsets −0x38, −0x30), then the screen region around the beam (the bounding box grown by 0x38 / 0x30 and the muzzle box) is redrawn from the backdrop.
- The shot's window covers the bounding box of the two end points, so it is a single overlay window on top of the sprite layer (`phasanim_open_beam_window`, window priority 8).

Combat-in-space phasers are a different system ([space-combat.md](space-combat.md)); the sprites `__PHASER.SPR/.MAC`, `3DPHASER.SPR` and `PHASER.3DV/.MTL` belong to that.

### Related one-shots after a hit

The same USE branch handles the medical items (0x7000 medical tricorder, 0x7004 med kit) on a crew member: it picks a stock reply from bridge conversation `@95,34,N` (`talk_dispatch_line`) from the target's health band, N being crew id + 6, + 0xf, + 0x18 or + 0x21, or 2 for a med kit used when nothing is wrong (and `@95,34,4` for using the medical tricorder on yourself). A med kit raises the patient's health to the stun level plus 2 or 4 and calls `Object::rejoin_team` to revive them [dec]. See [ui.md](ui.md#8-item-and-tricorder-use).

## 4. Ambient sound and the away loop

Each time the away screen is built, `awayteam_load_room_ambience` picks a looping ambient track from the world (`state+0x24`) and the screen (`state+0x20`); `awayteam_start_arrival_track` adds a random per-world "interlude" clip. The tables are in [sound.md](sound.md#5-away-mission-ambience).

The loop `away_mission_loop` runs until a screen change returns a code, polling windows with mode 2, restarting queued walks each pass, and freeing the cursor and item sprites when it ends.

## 5. The cursor and the modes

See [ui.md §2–3](ui.md#2-cursors) for the cursor sheet and the four modes. The part that belongs here is the hover logic (`awayteam_screen_hover`, called on every mouse move over the picture, y below 400):

- Find the object under the pointer (`awayteam_pick_object`; region/exit objects with walk type 2 and 3 are ignored).
- No object: clear the status line. In **WALK** mode, test `awaycurs_depth_scale_at(0, x, y)`. The cursor gets its "hot" frame if the point is on a walkable region. Other modes show the plain frame.
- An object: if it changed, rebuild the status line: "Look at / Walk to / Talk to / Use" plus the object's name (`obj+0x48`), or "Use *item* on *name*" when an item is held (`Object::describe_use` writes `"%s %s %s %s"`).
