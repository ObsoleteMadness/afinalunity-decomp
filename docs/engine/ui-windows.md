# Windows, speech bubbles, choice lists and menus

Every floating box in the game comes from one small window toolkit in `lib\newwins` (0x18xxx–0x21xxx): speech bubbles, the dialogue choice list, the turbolift and transporter menus, the hail list and the conversation replay. This page describes how it behaves, so that a new engine can match the original's look and feel. All coordinates are in the original 640×480 screen.

## 0. The toolkit

### Windows

A window is a node in a tree [dec]:

| Offset | Field |
|---|---|
| +0x00 | parent |
| +0x04 / +0x08 | previous / next sibling |
| +0x0c | first child |
| +0x14 | flags |
| +0x18 | rectangle, relative to the parent |
| +0x20 | absolute rectangle |
| +0x28 | number of handlers |
| +0x2c | event mask |
| +0x30 | handler array, 0x14 bytes each: event type byte, function pointer at +0x10 |
| +0x34 | saved background pixels, restored when the window closes |

All open windows are also kept in a global list sorted by priority (count at `0x18a640`, array at `0x18a644`). The list is re-sorted (`NewwinsWindow::get_layer`) when the dirty bit 0x40 at `0x18aa59` is set. The root window is `0x18aa44`.

When a hover causes a repaint, `NewwinsWindow::mark_overlapped` passes `newwins_restore_saved` an inclusive rectangle of four consecutive signed 16-bit values in left, top, right, bottom order. The restore routine clips the rectangle to the saved background and copies each affected scanline [asm `0x1b4c2`–`0x1b549`, `0x1b126`–`0x1b2b9`].

### Events

| Type | Event |
|---|---|
| 1, 2 | Mouse move |
| 3 | Left button down |
| 4 | Left button up |
| 5 | Key |
| 6 / 7 | Mouse enters / leaves the window |
| 8 | Draw |
| 9 | Idle |
| 10 | Poll |
| 11, 12 | Right button |

`newwins_dispatch` dispatches an event. It hit-tests the mouse position, then offers the event to the window's children and siblings. A handler returns -1 (not handled, keep looking), -2 (nothing) or -3 (cancel), or a result value.

The choice list builds a 20-byte handler record per registration, with the response index at `+0x0c` and the callback at `+0x10`. It registers `0x1ee01` for leave, `0x1edc8` for enter, and `0x1d575` for click [asm `0x1f259`–`0x1f2b4`]. `NewwinsWindow::add_item` copies the entire record into the row's handler array.

### The modal loop

`newwins_run_window_events(window, mode)` pumps events [dec]:

| Mode | Use |
|---|---|
| 0 | Pump once and return |
| 1 | Modal: loop until a handler returns a result (menus, plain bubbles) |
| 6 | Modal, used by conversations |
| 8 | Redraw once |
| 9 | Pump while a sound is playing (voice lines without a box) |

Behaviour inside the loop:
- **Key repeat** is throttled to one event per 0x48 clock units (¼ s).
- **Enter** (0x0d) is turned into a click at the mouse position, so the keyboard can choose the item under the cursor.
- **A click outside a menu returns -3 (cancel).** The holodeck's list is not modal and stays open; its Bridge button gives 0x7fff (`HOLODECK_LEAVE`).
- **Game time is frozen** while a modal menu is open; see [README § clock](README.md#the-clock-0x123-units--1-second).

### Frames

A boxed window is drawn as a 9-slice from `dialog.mrg`. A frame style is 8 × `{mrg frame number, width, height}`, in the order top-left, top-right, bottom-left, bottom-right, top, bottom, left, right. The window size is **rounded up to a whole number of edge tiles** (`FramedWindow::build_frame`), so boxes grow in steps of the tile size. The border pieces are child windows, and **dragging any border moves the window**.

| Style table | Frames | Tile sizes | Used for |
|---|---|---|---|
| `0x102f1c` | `dialog.mrg` 0–7 | All 8×8 | Speech bubbles and the choice list |
| `0x102f34` | `dialog.mrg` 0x11–0x18 | Top-left 44×19; top and bottom 8×16; left 40×6; right 16×6 | Menus (turbolift, transporter, hail, replay) |
| `0x102f4c` | none | | Fixed-rectangle lists |

`dialog.mrg` is loaded by `newwins_icon_map`, which also parses `icon.map` (object id → talking-head icon).

## 1. The speech bubble

`TalkWindow::TalkWindow(parent, x = 320, y = 200, text, speaker, vac, turnA, turnB)` [dec]:

- **Wrapping:** the text is word-wrapped to **320 pixels**. The gap between lines is half the font height. The box is at least **78 px** (0x4e) tall; short text is padded at the top.
- **Talking head:** a 30×57 portrait child window at (−25, h/2 − 19), which overlaps the left edge of the box. The portrait comes from `icon.map` for the speaker.
- **Position:** the window's **top-left** goes at (x, y) (talk.cpp passes the screen centre (320, 240)), but the override at `0x102f18` replaces it whenever it is set, and the shipped value is (100, 300). The window is then pushed back on screen at the right and bottom only: if x + w ≥ 640 then x = 640 − w, and the same for y [asm 0x1e539..0x1e9b0]. The override is saved in the save game's globals block ("dialogue talking pos") and is updated when the player drags the window (`TalkWindow::~TalkWindow`). Some modes swap it in for one call and then restore it. The admin menu uses (50, 455) (`cpputils_end_game`) [asm 0x1463c]. The viewscreen hail uses (320, 440) (`bridge_viewscreen_session`) [asm 0x63390].
- **Size** [asm 0x1e797..0x1e8ac, `FramedWindow::build_frame`]: with font height L = 16, the line step is L + L/2 = 24, the text block is h = 24n − 8, the top pad is L, the bottom pad is 3L/4 and the left pad is 29. If h + 28 < 78, a third of the shortfall is added to the top pad and the inside becomes h + 52. The inside width (text + 37) and height are each rounded up to whole 8 px edge tiles, then the 8 px frame is added on every side. The text starts at (x + 37, y + 8 + top pad). Checked against DOSBox: viewscreen bubbles of 1 and 2 lines, and the 7-line captain's log.
- **Speaker animation:** the speaker's sprite plays anim 2 (talk) while the bubble is up, and returns to idle afterwards.
- **Voice:** the `.vac` plays if sound is on and the file exists.
- **Dismissal:** the bubble closes automatically at `now + (strlen / 12) × 150` clock units, which is about 0.5 s per 12 characters. It also closes on a click or key anywhere, because a full-screen invisible child window takes events 3 and 5.
- **Text off:** if subtitles are off (`0x102abc == 0`) and the speaker has a sprite on screen, **no box is drawn**. The voice plays with the talk animation only, in modal mode 9.

## 2. The choice list

`ScrollTextWindow::ScrollTextWindow(parent, 320, 200, strings, n)` returns the index of the chosen line [dec]:

- **Layout:** each option is word-wrapped to 320 px. Line spacing is h + h/3 (h = font height), with an extra 1.5h between options.
- **Height and scrolling:** the box is at most **250 px** (0xfa) tall, cut down to whole lines. If the options don't fit, up and down scroll buttons appear at the right edge, 29 px wide: `dialog.mrg` frames 0xb–0xd for up, 0xe–0x10 for down.
- **Position:** centred on (320, 200), unless the override at `0x102f14` is set. In the shipped data it is (400, 300); the holodeck sets (50, 50). It is saved as "dialogue scrollable pos".
- **Hover:** the option under the mouse is highlighted (enter/leave events). A click returns its index.
- **Fixed-rectangle mode:** when `0x102f6c` is not -1, the list is drawn into the fixed rectangle `0x102f6c..0x102f70`, using frames 0x19–0x1e, instead of floating. The setter takes (x0, y0, x1, y1).

The CHOICE result and conversations with several enabled player lines both use this list ([conversations.md](conversations.md#3-running-a-situation)).

## 3. Menus

`PopupMenuWindow::PopupMenuWindow(parent, x, y, items[], n)` takes items `{char* label; int id}` [dec]:
- one row per item, highlighted on hover;
- a click returns the item's **id**;
- a click outside returns -3;
- it uses the menu frame style (`0x102f34`).

### Turbolift (from the bridge)

`bridge_room_empty` [dec]:
1. Play `dooropen.rac`; the door sprite plays anim 1 (opening).
2. Open the menu at **(447, 85)** with the table at `0x160c98`:

   | Label | Id (next mode) |
   |---|---|
   | Transporter | 1 |
   | Engineering | 9 |
   | Holodeck | 10 |

3. On a choice, the door plays anim 3 with `doorclos.mac`, and the engine waits for animation flag 4 (the closing anim has finished) before switching mode. On cancel the door closes and the game stays on the bridge.

### Transporter room

`transprm_exit_menu`: the same menu, at **(0, 111)**, with the table at `0x161348`: Bridge = 0, Engineering = 9, Holodeck = 10.

The ids are the top-level mode numbers ([README](README.md#architecture-in-one-page)). Combat is 7, but it is not on any menu.

### Hail menu (bridge)

`bridge_choose_occupant` builds a menu of up to **10** active objects that can be hailed. Object `0x5f0401` is always moved to the top. If nothing can be hailed, a crew member says a talk line instead of showing an empty menu.

Picking an entry opens the **viewscreen call** `bridge_viewscreen_session(incoming, obj)` (viewscr.cpp) [dec]:
- VIEWSCR.RM is shown (palette 0x23) with VIEWSCAN.SPR.
- The caller's viewscreen sprite comes from `viewscr_pick_sprite` and sits at (320, 240). It is the object's `sprite_id` (runtime +0xe). For a missing caller, or a sprite_id of −1 or −2, the Enterprise's +0xc is used, and if that is −1 too, `vwspace.spr` (0x30f) or `vwwarped.spr` (0x30b) is shown depending on the warp state.
- A black box is filled at (9,394)–(56,444).
- The bubble origin is set to (320, 440).
- The talk then runs: `viewscr_hail` runs the player's hail (the object's talk string), and `viewscr_run_transmission` runs an incoming call (conversation `0x211580`).
- Afterwards, `0x211584` in 10..16 returns bridge mode 7 (space combat).

### Replay conversation

`bridge_previous_conversation`, the bridge's "Replay Conv" button [dec]:
- A menu at **(10, 10)** lists "Previous conversation" and "Conversation N" for each recorded conversation.
- Choosing one shows its transcript in a one-item choice list.
- **Backspace** replays the last three voice files (they are kept in the save game).
- **Esc** opens the admin menu.
- With no history it shows "No records".

## Checklist for a new engine

- Use one 9-slice window with draggable borders. Round sizes up to the tile size.
- Bubble: 320 px wrap; minimum height 78; portrait hanging off the left edge; closes on any click or after `len/12 × 0.515 s`; no box when subtitles are off.
- Choice list: 320 px wrap; at most 250 px tall with scroll arrows; hover highlight; default position (400, 300).
- Menus: hover rows; click outside cancels; Enter clicks under the cursor; key repeat every ¼ s.
- Freeze game time while a modal window is open.
