/** @file recorder.cpp
 *  @brief Writes a script from what somebody plays (recorder.h).  Compiled as the game's own files are, like player.cpp.
 *  @cflags -5s -ot -s */
#include <ctype.h>
#include <stdio.h>
#include "types.h"
#include "text.h"
#include "script.h"
#include "view.h"
#include "recorder.h"
#include "../layer.h"
#include "../version.h"
#include "adminmnu.h"
#include "away.h"
#include "awayteam.h"
#include "bridge.h"
#include "astro.h"
#include "codes.h"
#include "lists.h"
#include "object_codes.h"
#include "panel.h"
#include "globals.h"
#include "space_env.h"
#include "space.h"
#include "geoload.h"
#include "tactical_controls.h"
#include "transp_pad.h"
#include "transprm.h"
#include "tricord.h"

extern Sprite *g_admin_sprite;
extern ListNode *g_loaded_objects, *g_transporter_dst_list;
extern NewwinsWindow *g_admin_panel, *g_bridge_course_windows[];
extern char g_admin_mode, g_speech_text_enabled;
extern int g_admin_slot, g_space_page;
extern AstroScreen g_astro_screen;
extern int astro_result_space(void);
extern long astro_open_course_panel(NewwinsWindow *window, WinInput *ev, WinInput *arg);
extern int astro_engage_pressed(NewwinsButton *button, int item, int event);

enum { CALM_MS = 2000, STEADY_MS = 300, WRITE_MS = 500, LONGEST_WAIT_MS = 5000, SHORTEST_WAIT_MS = 500, USUAL_PATIENCE = 180 };
enum { PHASER = 0x7003, PHASER_ROWS = 4 };      /* four rows of the slider are one setting */
enum { SLOT_TOP = 0x12, SLOT_LINE = 21, SLOTS = 9, PADS = 4, SHIPS = 8, COURSES = 2, ITEM_SLOTS = 6 };
enum { YES_LEFT = 0xbc, YES_TOP = 0xa8, YES_RIGHT = 0x11a, YES_BOTTOM = 0xb9 };     /* the menu's question before a new game */
enum { LONGEST_LINE = 400, SAID_LETTERS = 60, MOST_LINES = 60, MOST_CHANGES = 12 };

/** Where the game is, when it stays there. */
struct Place { Text mode; int world, screen; };
/** A thing as it was when the player acted. */
struct Known { int id, state; bool active; };
enum Kind { NOTHING, OTHER, BRIDGE_PLACE, GET, USE, USE_ITEM, ATTACK };
/** What the player did, and what came of it: a few lines of the script. */
struct Step {
    Kind kind;
    Text before;                    /**< lines before the command */
    Text command;
    int thing, item;
    List<Text> answers;             /**< the choices, in the order in which they were made */
    List<Text> heard;               /**< what was said, and other comments */
    List<Known> known;
    Place from, to;
    unsigned since, arrived;
    bool had_item, sunk, disabled;
    bool away;                      /**< somebody of the away team does it */
    bool acts;                      /**< it is more than to walk or to look */
    bool goes;                      /**< it can lead to another room */
    bool over;                      /**< the game has waited for the player since: `result` stays as it is */
    Text result;                    /**< the condition that shows that the command has worked */
    Step() { kind = NOTHING; thing = item = -1; since = arrived = 0; had_item = sunk = disabled = away = acts = goes = over = false; from.world = from.screen = to.world = to.screen = -1; }
};

static bool records;
static long settled;                /**< the steps before this place of the file are complete */
static int tail_length;             /**< of what the file has behind it: the last step, which is written again as it goes on, and `quit` */
static Text tail;
static Step step;
static unsigned written_at, calm_since, pressed_at;
static bool calm;                   /**< the game has waited for the player since the last step: what happens now is not its result */
static int person, phaser, difficulty;
static List<int> named;             /**< the things that a comment has named in this room */

/** Where the step of a save is in the file. */
struct Saved { int slot; long place; int difficulty; };
static List<Saved> saves;

/* ---- the text ---- */

static Text number_text(const char *format, int number) {
    char text[40];
    sprintf(text, format, number);
    return Text(text);
}
static Text id_text(int id) { return number_text("%06x", id); }
/** One line without what a script cannot read again. */
static Text line_of(const Text &text, int most) {
    Text line;
    for (int i = 0; i < text.size() && line.size() < most; i++) line.add((unsigned char)text.at(i) < ' ' ? ' ' : text.at(i));
    return line;
}
static void add_line(Text &text, const Text &line) { text.add(line.c_str()); text.add("\n"); }
static void hear(const Text &line) { if (step.heard.size() < MOST_LINES) step.heard.push_back(line); }

/** The longer something took, the longer the script may wait for it. */
static Text patience(unsigned milliseconds) {
    int seconds = (int)(milliseconds / 1000) * 3 + 60;
    return seconds <= USUAL_PATIENCE ? Text() : number_text(" within %d", (seconds + 59) / 60 * 60);
}
static const Known *known_thing(int id) {
    for (int i = 0; i < step.known.size(); i++) if (step.known[i].id == id) return &step.known[i];
    return 0;
}
static bool moved_on(void) { return !step.to.mode.is(step.from.mode.c_str()) || step.to.world != step.from.world || step.to.screen != step.from.screen; }
/** What else the command has changed: a state if there is one, else something that came or went. */
static Text side_effect(void) {
    char text[60];
    Text other;
    for (ListNode *node = g_loaded_objects; node; node = node->next) {
        Object *now = (Object *)node->data;
        const Known *before = known_thing(now->id);
        if (!before) continue;
        bool active = (now->flags.packed & OBJ_ACTIVE) != 0;
        if (before->state != now->state) { sprintf(text, "state %06x %d", now->id, now->state); return Text(text); }
        if (before->active != active && other.empty()) { sprintf(text, "%s %06x", active ? "active" : "gone", now->id); other = text; }
    }
    return other;
}
/** The condition that shows that the command has worked, or nothing. */
static Text find_result(void) {
    char text[60];
    if (step.kind == BRIDGE_PLACE && moved_on() && (step.to.mode.is("away") || step.to.mode.is("transporter") || step.to.mode.is("astro"))) {
        Text mode_text("mode ");
        mode_text.add(step.to.mode.c_str());
        return mode_text;
    }
    if (moved_on()) {
        /* somebody who starts to talk ends a walk: the script clicks again */
        if (!step.goes || !step.to.mode.is("away")) return Text();
        sprintf(text, "world %x %x", step.to.world, step.to.screen);
        return text;
    }
    if (step.kind != GET && step.kind != USE && step.kind != USE_ITEM) return step.acts ? side_effect() : Text();
    if (step.kind == GET) return item_place(step.thing) >= 0 ? number_text("have %06x", step.thing) : Text();
    const Known *before = known_thing(step.thing);
    Object *now = object_find_loaded(step.thing);
    bool given = step.item >= 0 && step.had_item && item_place(step.item) < 0;
    if (given && (!before || !now || before->state == now->state)) return number_text("not have %06x", step.item);
    if (!before || !now) return side_effect();
    if (before->active && !(now->flags.packed & OBJ_ACTIVE)) return number_text("gone %06x", step.thing);
    if (before->state == now->state) return side_effect();
    sprintf(text, "state %06x %d", step.thing, now->state);
    return Text(text);
}
static Text aim(void) {
    const Known *before = known_thing(step.thing);
    const Object *now = object_find_loaded(step.thing);
    /* what the thing itself does later still belongs to it: a field unit takes its time */
    bool later = step.kind != GET && before && now && before->state != now->state;
    if (!step.over || later || moved_on()) step.result = find_result();
    return step.result;
}
/** What the player saw happen in the room before doing the next thing: the script waits for it too. */
static void add_waits(Text &text) {
    enum { MOST = 3 };
    int count = 0;
    if (!step.acts || moved_on()) return;
    for (ListNode *node = g_loaded_objects; node && count < MOST; node = node->next) {
        Object *now = (Object *)node->data;
        const Known *before = known_thing(now->id);
        char line[60];
        if (!before || before->state == now->state || !(now->flags.packed & OBJ_ACTIVE) || now->id >> 8 != (g_vmstate->world << 8 | g_vmstate->screen)) continue;
        sprintf(line, "state %06x %d", now->id, now->state);
        if (step.result.is(line)) continue;
        text.add("until ");
        add_line(text, line);
        count++;
    }
}
/** The step as it is now. */
static Text write_step(void) {
    Text text = step.before;
    int i;
    /* the player takes the last wish first */
    for (i = step.answers.size() - 1; i >= 0; i--) { text.add("say "); add_line(text, step.answers[i]); }
    if (step.kind == ATTACK) {
        if (!step.sunk && !step.disabled) text.add("# not to its end: ");
        text.add(step.command.c_str());
        if (step.disabled && !step.sunk) { text.add(" => disabled \""); text.add(step.command.from(7).c_str()); text.add("\""); }
        text.add("\n");
    } else if (!step.command.empty()) {
        Text wanted = aim();
        if (wanted.find("gone ") == 0) { text.add("until active "); add_line(text, wanted.from(5)); }      /* a thing is also gone while its room is still loaded */
        text.add(step.command.c_str());
        if (!wanted.empty()) { text.add(" => "); text.add(wanted.c_str()); }
        text.add("\n");
        add_waits(text);
    }
    if (moved_on() && ((step.kind != BRIDGE_PLACE && !step.goes) || aim().empty())) {
        char line[60];
        if (!step.to.mode.is(step.from.mode.c_str())) sprintf(line, "%s mode %s", step.to.mode.is("tactical") ? "await" : "until", step.to.mode.c_str());     /* a ship that is met is chance */
        else sprintf(line, "until world %x %x", step.to.world, step.to.screen);
        text.add(line);
        add_line(text, patience(step.arrived - step.since));
    }
    for (i = 0; i < step.heard.size(); i++) { text.add("#   "); add_line(text, step.heard[i]); }
    int changes = 0;
    for (ListNode *node = g_loaded_objects; node && changes < MOST_CHANGES; node = node->next) {
        Object *now = (Object *)node->data;
        const Known *before = known_thing(now->id);
        if (!before) continue;
        bool active = (now->flags.packed & OBJ_ACTIVE) != 0;
        if (before->state == now->state && before->active == active) continue;
        char line[100];
        sprintf(line, "#   %06x %.30s:", now->id, now->name);
        text.add(line);
        if (before->state != now->state) { sprintf(line, " state %d -> %d", before->state, now->state); text.add(line); }
        if (before->active != active) text.add(active ? " appears" : " is gone");
        text.add("\n");
        changes++;
    }
    return text;
}
/** Writes the last step over what the file has of it, so that nothing is lost when the program ends. */
static void write_tail(void) {
    Text now = write_step();
    if (now.is(tail.c_str())) return;
    Text whole = now;
    whole.add("quit\n");               /* the next step takes its place */
    script_record(settled, whole.c_str(), whole.size(), tail_length - whole.size());
    if (whole.size() > tail_length) tail_length = whole.size();
    tail = now;
}
/** The last step is over. */
static void seal(void) {
    write_tail();
    settled += tail.size();
    /* what is left of a longer text is overwritten by the next one */
    tail_length -= tail.size();
    tail.clear();
}

/* ---- steps ---- */

static void remember_things(void) {
    step.known.clear();
    for (ListNode *node = g_loaded_objects; node; node = node->next) {
        Object *object = (Object *)node->data;
        Known known;
        known.id = object->id;
        known.state = object->state;
        known.active = (object->flags.packed & OBJ_ACTIVE) != 0;
        step.known.push_back(known);
    }
}
static void tell_difficulty(void) {
    static const char *const LEVELS[] = {"easy", "normal", "hard"};
    if (difficulty == g_difficulty || g_difficulty < 0 || g_difficulty > 2) return;
    difficulty = g_difficulty;
    step.before.add("difficulty ");
    add_line(step.before, LEVELS[difficulty]);
}
/** Something new begins; what follows belongs to it. */
static void begin(Kind kind, const Text &command) {
    Place here = step.to;
    seal();
    step = Step();
    step.kind = kind;
    step.command = command;
    step.from = step.to = here;
    step.since = step.arrived = script_milliseconds();
    remember_things();
    calm = false;
    calm_since = 0;
    tell_difficulty();
}
static void begin_save(int slot) {
    begin(OTHER, number_text("save %d", slot));
    Saved saved;
    saved.slot = slot;
    saved.place = settled;
    saved.difficulty = difficulty;
    for (int i = 0; i < saves.size(); i++) if (saves[i].slot == slot) { saves[i] = saved; return; }
    saves.push_back(saved);
}
/** What came after the save is undone, so the script leaves it out: it goes on as if the player had done it right at once. */
static void begin_load(int slot) {
    begin(OTHER, number_text("load %d", slot));
    int i, at = -1;
    for (i = 0; i < saves.size(); i++) if (saves[i].slot == slot) at = i;
    if (at < 0) return;               /* of an earlier day */
    long place = saves[at].place;
    for (i = 0; i < saves.size(); i++) if (saves[i].place > place) saves[i].slot = -1;
    tail_length += (int)(settled - place);
    settled = place;
    step.command = number_text("save %d", slot);
    step.before = Text("replay 5\n");      /* it went wrong once, so it can again */
    step.known.clear();
    hear("(loaded again: what was done in between is left out)");
    difficulty = saves[at].difficulty;
    tell_difficulty();
    person = phaser = -1;
    named.clear();
}
static void name_thing(const Object *object) {
    for (int i = 0; i < named.size(); i++) if (named[i] == object->id) return;
    named.push_back(object->id);
    char line[80];
    sprintf(line, "# %06x is %.40s", object->id, object->name);
    add_line(step.before, line);
}
/** An action on an away mission: who does it, and with which power of the phaser, comes first. */
static void begin_away(Kind kind, const Text &command, const Object *thing, const Object *item) {
    /* the game forgets it when somebody starts to talk, and the player tries again: so does the script */
    if (kind == GET && step.kind == GET && step.thing == thing->id && person == g_away_person && !moved_on() && item_place(thing->id) < 0) {
        calm = step.over = false;
        calm_since = 0;
        return;
    }
    bool follows = step.away || step.to.mode.is("away");
    begin(kind, command);
    if (follows) step.before.add("settle\n");       /* the player had to wait as well */
    step.away = true;
    step.goes = kind == USE || kind == USE_ITEM || command.find("walk ") == 0;
    step.acts = command.find("walk ") != 0 && command.find("look ") != 0;
    step.thing = thing ? thing->id : -1;
    step.item = item ? item->id : -1;
    step.had_item = item && item_place(item->id) >= 0;
    if (item) name_thing(item);
    if (thing) name_thing(thing);
    if (person != g_away_person) { person = g_away_person; add_line(step.before, number_text("who %d", person)); }
    if (item && item->id == PHASER && phaser != g_vmstate->phaserSetting) { phaser = g_vmstate->phaserSetting; add_line(step.before, number_text("phaser %d", phaser * PHASER_ROWS + PHASER_ROWS - 1)); }
}
/** A click that no other command describes. */
static void begin_click(int x, int y) {
    char line[40];
    unsigned now = script_milliseconds(), waited = now - pressed_at;
    bool follows = step.command.find("click ") == 0;
    sprintf(line, "click %d %d", x, y);
    begin(OTHER, line);
    if (is_mode("bridge")) step.before.add("settle\nuntil mode bridge\n");       /* the star map may open by itself, and get the click */
    else if (is_mode("away")) step.before.add("settle\n");
    else if (follows && waited >= SHORTEST_WAIT_MS) add_line(step.before, number_text("wait %d", waited > LONGEST_WAIT_MS ? (int)LONGEST_WAIT_MS : (int)waited));
}

static bool in_transporter;         /**< the player chooses the team; on the easy level it goes by itself */
static void follow_place(bool acts);

/* ---- the mouse ---- */

static bool inside(const WindowRect &rect, int x, int y) { return x >= rect.left && x <= rect.right && y >= rect.top && y <= rect.bottom; }
/** The window under the pointer whose click goes to `callback`, or a button there that calls it. */
static NewwinsWindow *under(const void *callback, int x, int y) {
    Windows windows = reachable();
    for (int i = 0; i < windows.size(); i++) {
        if (!inside(windows[i]->rect, x, y)) continue;
        if (handler_of(windows[i], WIN_PRESS, callback)) return windows[i];
        WinHandler *button = handler_of(windows[i], WIN_PRESS, (const void *)newwins_button_press);
        if (button && button->arg == (intptr)callback) return windows[i];
    }
    return 0;
}
static bool anything_under(int x, int y) {
    Windows windows = reachable();
    for (int i = 0; i < windows.size(); i++) {
        if (!inside(windows[i]->rect, x, y)) continue;
        for (int k = 0; k < windows[i]->handler_count; k++) if (windows[i]->handlers[k].event == WIN_PRESS) return true;
    }
    return false;
}

static Object *thing_at(int x, int y) {
    WinInput where;
    memset(&where, 0, sizeof where);
    where.x = x;
    where.y = y;
    return awayteam_pick_object(&where);
}
static Text act_text(const char *verb, const Object *thing) {
    Text text(verb);
    text.add(" ");
    text.add(id_text(thing->id).c_str());
    return text;
}
static Text use_text(const Object *item, const Object *thing) {
    Text text = act_text("use", item);
    text.add(" on ");
    text.add(id_text(thing->id).c_str());
    return text;
}

/** USE without an item waits for the release: something can be dragged to the inventory or onto something else. */
static Object *taken;
static int taken_x, taken_y;

static void use_on(Object *item, Object *thing) {
    /* the click that took the item in hand belongs to this one */
    if (step.kind == USE_ITEM && step.item == item->id && step.thing < 0 && !moved_on()) {
        step.command = use_text(item, thing);
        step.thing = thing->id;
        name_thing(thing);
        calm = step.over = false;
        calm_since = 0;
        return;
    }
    begin_away(USE_ITEM, use_text(item, thing), thing, item);
}
static void press_item(int slot) {
    int place = g_away_first_item + slot;
    if (place >= g_away_items_used) return;
    Object *item = object_find_loaded(g_away_items[place].id);
    if (!item) return;
    Object *held = g_away_selected_item ? object_find_loaded(g_away_selected_item->id) : 0;
    if (held == item) return;                               /* it is put back */
    if (g_away_verb == VERB_LOOK) begin_away(OTHER, act_text("look", item), item, 0);
    else if (held && g_away_verb == VERB_USE) use_on(held, item);
    else begin_away(USE_ITEM, act_text("use", item), 0, item);
}
static void press_room(int x, int y) {
    Object *thing = thing_at(x, y);
    bool still = g_vmstate->startup.no_walking != 0;
    char walk[40];
    sprintf(walk, "walk %d %d", x, y);
    if (!thing) {
        if (g_away_verb == VERB_WALK && !still) begin_away(OTHER, walk, 0, 0);
        return;
    }
    switch (g_away_verb) {
    case VERB_LOOK: begin_away(OTHER, act_text("look", thing), thing, 0); break;
    case VERB_TALK: begin_away(OTHER, act_text("talk", thing), thing, 0); break;
    case VERB_WALK:
        if (still) { if (thing->walkType == WALK_HOT_SPOT) begin_away(USE, act_text("use", thing), thing, 0); }
        else if (thing->walkType == WALK_HOT_SPOT && thing->width > 1) begin_away(OTHER, walk, 0, 0);
        else begin_away(OTHER, act_text("walk", thing), thing, 0);
        break;
    case VERB_USE: {
        Object *held = g_away_selected_item ? object_find_loaded(g_away_selected_item->id) : 0;
        if (held) use_on(held, thing);
        else { taken = thing; taken_x = x; taken_y = y; }
        break;
    }
    }
}
static void press_away(int x, int y) {
    if (y <= ROOM_LAST_LINE) { press_room(x, y); return; }
    for (int i = 0; i < ITEM_SLOTS; i++) if (inside(g_away_item_windows[i]->rect, x, y)) { press_item(i); return; }
    if (under((const void *)awayteam_contact_ship, x, y)) begin_click(x, y);
}
static void release_away(int x, int y) {
    Object *thing = taken;
    taken = 0;
    if (!thing || !g_vmstate || !g_away_item_windows[0]) return;
    if (inside(g_away_item_windows[0]->rect, x, y) || (x > g_away_item_windows[0]->rect.left && x < g_away_item_windows[ITEM_SLOTS - 1]->rect.right && y > g_away_item_windows[0]->rect.top)) {
        begin_away(GET, act_text("get", thing), thing, 0);
        return;
    }
    if (y > ROOM_LAST_LINE) return;
    Object *hit = thing_at(x, y);
    if (hit == thing) begin_away(USE, act_text("use", thing), thing, 0);
    else if (hit) {
        char line[60];
        sprintf(line, "drag %d %d %d %d", taken_x, taken_y, x, y);
        begin_away(OTHER, line, thing, 0);
        name_thing(hit);
    }
}

static void press_bridge(int x, int y) {
    struct Hotspot { char *label; };
    NewwinsWindow *window = under((const void *)bridge_room_empty, x, y);
    if (window) {
        Text command("bridge ");
        command.add(((Hotspot *)handler_of(window, WIN_PRESS, (const void *)bridge_room_empty)->arg)->label);
        begin(BRIDGE_PLACE, line_of(command, LONGEST_LINE));
        return;
    }
    for (int i = 0; i < COURSES; i++) if (g_bridge_course_windows[i] && inside(g_bridge_course_windows[i]->rect, x, y)) { begin_click(x, y); return; }
}

/** The star map as it was opened: what the player changes on it is told when the ship leaves. */
static bool map_open;
static AstroPoint map_sector, map_cell;
static long map_warp;
static bool same_point(const AstroPoint &a, const AstroPoint &b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
static void look_at_map(void) {
    if (!is_mode("astro")) { if (!is_mode("busy")) map_open = false; return; }
    if (map_open) return;
    map_open = true;
    map_sector = g_astro_screen.space_cell;
    map_cell = g_astro_screen.sector_cell;
    map_warp = g_astro_screen.warp;
}
static void press_map(int x, int y) {
    enum { SECTOR_CELLS = 20 };
    if (under((const void *)astro_result_space, x, y)) { begin_click(x, y); return; }
    if (!under((const void *)astro_engage_pressed, x, y)) return;
    char line[60];
    const AstroPoint &sector = g_astro_screen.space_cell, &cell = g_astro_screen.sector_cell;
    if (!same_point(sector, map_sector) || !same_point(cell, map_cell)) {
        sprintf(line, "course %d %d %d", (int)(sector.x * SECTOR_CELLS + cell.x), (int)(sector.y * SECTOR_CELLS + cell.y), (int)(sector.z * SECTOR_CELLS + cell.z));
        begin(OTHER, line);
        map_sector = sector;
        map_cell = cell;
    }
    if (g_astro_screen.warp > map_warp) {
        sprintf(line, "warp %d.%02d", (int)g_astro_screen.warp / 100, (int)g_astro_screen.warp % 100);
        begin(OTHER, line);
        map_warp = g_astro_screen.warp;
    }
    if (!(step.command.is("engage") && step.to.mode.is("astro"))) begin(OTHER, "engage");       /* else the ship has not left */
}

static bool on_control(int control, int x, int y) {
    const Panel &panel = g_space_env->panels[g_space_page];
    if (!panel.items || (unsigned)control >= panel.count) return false;
    const PanelItem &item = panel.items[control];
    return item.visible && x >= item.left && x <= item.right && y >= item.top && y <= item.bottom;
}
static void press_tactical(int x, int y) {
    if (!g_space_env || !g_combat_state) return;
    if (on_control(CONTROL_FIRE_PHASERS, x, y) || on_control(CONTROL_FIRE_TORPEDO, x, y) || on_control(CONTROL_FIRE_ALL, x, y)) {
        const CombatShip *ship = g_combat_state->target;
        if (!ship || ship == g_combat_state->player) return;
        Text command("attack ");
        command.add(ship->name);
        if (!(step.kind == ATTACK && step.command.is(command.c_str()))) begin(ATTACK, command);
        return;
    }
    if (on_control(CONTROL_CLOSE, x, y) || on_control(CONTROL_ANSWER_HAIL, x, y)) {
        /* `play on` does it when the battle is over */
        if (other_ships() && !(step.command.is("leave_battle") && step.to.mode.is("tactical"))) begin(OTHER, "leave_battle");
        return;
    }
    if (g_space_page == SPACE_PAGE_OVERVIEW && (on_control(CONTROL_SELF_DESTRUCT, x, y) || on_control(CONTROL_DELEGATE, x, y))) { begin_click(x, y); return; }
    char line[60];
    sprintf(line, "(a click at %d, %d of the tactical screen)", x, y);
    hear(line);
}

static void press_menu(int x, int y) {
    if (!g_admin_panel) return;
    if (g_admin_mode == ADMIN_CHOOSE_LOAD) {
        int line = y - g_admin_panel->rect.top - SLOT_TOP, slot = line / SLOT_LINE;
        if (inside(g_admin_panel->rect, x, y) && line > 0 && slot < SLOTS && line % SLOT_LINE) begin_load(slot + 1);
    } else if (g_admin_mode == ADMIN_NEW_GAME && x > YES_LEFT && x < YES_RIGHT && y > YES_TOP && y < YES_BOTTOM && settled + tail_length > 0 && !step.to.mode.empty())
        begin(OTHER, "# The player begins a new game here. A script cannot: what follows is a script of its own.");
}

static void press(int x, int y) {
    List<Choice> list = choices();
    if (g_admin_sprite) { press_menu(x, y); return; }
    for (int i = 0; i < list.size(); i++)
        if (list[i].window && inside(list[i].window->rect, x, y)) {
            Text heard("> ");
            heard.add(line_of(list[i].text, LONGEST_LINE).c_str());
            hear(heard);
            step.answers.push_back(line_of(list[i].text, LONGEST_LINE));
            return;
        }
    const char *now = mode();
    if (strcmp(now, "away") == 0) press_away(x, y);
    else if (strcmp(now, "bridge") == 0) press_bridge(x, y);
    else if (strcmp(now, "astro") == 0) press_map(x, y);
    else if (strcmp(now, "tactical") == 0) press_tactical(x, y);
    else if (strcmp(now, "engineering") == 0) begin_click(x, y);
    else if (strcmp(now, "transporter") == 0) {
        if (under((const void *)transprm_exit_menu, x, y)) begin_click(x, y);
    } else if (strcmp(now, "busy") == 0 && anything_under(x, y) && !under((const void *)tricord_result_close, x, y) && !under((const void *)awayteam_handle_action_event, x, y) &&
               !under((const void *)astro_open_course_panel, x, y)) begin_click(x, y);
}
void recorder_button(int button, int down, int x, int y) {
    if (!records || !g_vmstate || button != LEFT_BUTTON) return;
    if (!down) { release_away(x, y); return; }
    taken = 0;
    if (is_mode("transporter")) in_transporter = true;
    follow_place(true);
    press(x, y);
    pressed_at = script_milliseconds();
}
void recorder_key(unsigned key) {
    enum { RETURN = 13 };
    if (records && g_admin_sprite && g_admin_mode == ADMIN_SAVE && (key & 0xff) == RETURN) begin_save(g_admin_slot + 1);
}

/* ---- what happens ---- */

static void hear_talk(void) {
    static const TalkWindow *last;
    static Text last_words;
    TalkWindow *talk = choices().empty() ? talk_box() : 0;
    if (!talk) { last = 0; return; }
    Text words = line_of(words_of(talk), LONGEST_LINE);
    if (talk == last && words.is(last_words.c_str())) return;
    last = talk;
    last_words = words;
    Object *speaker = talk->speaker >= 0 ? object_find_loaded(talk->speaker) : 0;
    /* the team talks among itself on a mission, whenever it likes */
    bool story = !step.to.mode.is("away") || (speaker && speaker->id >= CREW);
    if (calm) {
        if (!story) return;
        if (step.to.mode.is("bridge") || step.to.mode.is("away")) {
            Text command("await said \"");
            int end = 0, i;
            for (i = 0; i <= words.size() && i <= SAID_LETTERS; i++) if (i == words.size() || words.at(i) == ' ' || words.at(i) == '"') { end = i; if (i == words.size() || words.at(i) == '"') break; }
            command.add(words.part(0, end).c_str());
            command.add("\"");
            command.add(patience(script_milliseconds() - calm_since).c_str());
            begin(OTHER, command);
        }
    }
    Text line(speaker ? speaker->name : "-");
    line.add(": ");
    line.add(words.c_str());
    hear(line);
}

static Text team;
static Text team_text(void) {
    Text text("beam");
    for (int i = 0; i < PADS; i++) if (g_transp_pads[i].crew_obj_id >= 0) text.add(number_text(" %x", g_transp_pads[i].crew_obj_id).c_str());
    for (ListNode *node = g_transporter_dst_list; node; node = node->next) text.add(number_text(" %06x", ((Object *)node->data)->id).c_str());
    return text;
}

/** Follows the game from one screen and one room to the next.  Only where it stays counts, or where the player acts. */
static void follow_place(bool acts) {
    static Place seen;
    static unsigned since;
    unsigned now = script_milliseconds();
    Place place;
    place.mode = mode();
    place.world = g_vmstate->world;
    place.screen = g_vmstate->screen;
    if (place.mode.is("transporter")) {
        if (!in_transporter) return;
        if (step.to.mode.is("transporter")) { if (g_transp_pads[0].crew_obj_id >= 0 || !team_text().is("beam")) team = team_text(); }
    }
    if (place.mode.is("busy") || place.mode.is("talk") || place.mode.is("choice") || place.mode.is("admin")) { seen.mode.clear(); return; }
    if (place.mode.is("tactical") && !(g_combat_state && g_combat_state->player)) { seen.mode.clear(); return; }      /* the opening film */
    if (!place.mode.is("away")) { place.world = WORLD_ENTERPRISE; place.screen = 0; }
    if (!place.mode.is(seen.mode.c_str()) || place.world != seen.world || place.screen != seen.screen) { seen = place; since = now; if (!acts) return; }
    if (now - since < STEADY_MS && !acts) return;
    if (place.mode.is(step.to.mode.c_str()) && place.world == step.to.world && place.screen == step.to.screen) return;
    if (step.to.mode.is("astro") && !step.from.mode.is("astro") && !contains(step.command, "Astrogation")) {
        step.to = step.from;         /* a map that opened and closed by itself: the script would wait for a moment that may not come */
        if (place.mode.is(step.to.mode.c_str()) && place.world == step.to.world && place.screen == step.to.screen) return;
    }
    if (step.to.mode.is("transporter") && place.mode.is("away")) begin(OTHER, team);
    else if (calm && place.mode.is("astro") && step.kind == BRIDGE_PLACE && contains(step.command, "Astrogation") && !moved_on()) {}      /* the map had another panel first */
    else if (calm) { unsigned from = calm_since; begin(NOTHING, ""); step.since = from; }
    if (!place.mode.is("transporter")) in_transporter = false;
    if (!place.mode.is(step.to.mode.c_str())) phaser = -1;
    person = -1;                    /* the script may have tried it with somebody else in the last room */
    named.clear();
    tell_difficulty();
    step.to = place;
    step.arrived = now;
    calm_since = 0;
}

/** Tells how a battle goes. */
static void follow_battle(void) {
    static bool fighting, out_of_it[SHIPS];
    static const CombatShip *aimed;
    static unsigned since;
    if (!is_mode("tactical") || !g_combat_state || !g_combat_state->player) { if (step.to.mode.is("bridge")) fighting = false; return; }
    if (!step.to.mode.is("tactical")) return;
    int i;
    if (!fighting) {
        fighting = true;
        aimed = 0;
        since = script_milliseconds();
        for (i = 0; i < SHIPS; i++) {
            const CombatShip *ship = g_combat_state->ships[i];
            out_of_it[i] = false;
            if (ship && ship != g_combat_state->player) { Text line("in the battle: "); line.add(ship->name); hear(line); }
        }
    }
    Text time = number_text("%d s: ", (int)((script_milliseconds() - since) / 1000));
    if (g_combat_state->target != aimed) {
        aimed = g_combat_state->target;
        if (aimed) { Text line = time; line.add("the target is "); line.add(aimed->name); hear(line); }
    }
    for (i = 0; i < SHIPS; i++) {
        const CombatShip *ship = g_combat_state->ships[i];
        if (!ship || ship == g_combat_state->player || out_of_it[i]) continue;
        bool sunk = ship->destroyed || (ship->flags & SHIP_BLOWN_UP), disabled = (ship->flags & SHIP_DISABLED) != 0;
        if (!sunk && !disabled) continue;
        out_of_it[i] = true;
        Text line = time;
        line.add(ship->name);
        line.add(sunk ? " is destroyed" : " is disabled");
        hear(line);
        if (step.kind == ATTACK && step.command.from(7).is(ship->name)) { step.sunk = sunk; step.disabled = disabled; }
    }
}

void recorder_step(void) {
    if (!records || !g_vmstate) return;
    unsigned now = script_milliseconds();
    if (!script_running()) g_speech_text_enabled = 1;       /* without the text there is no box whose words could be told */
    look_at_map();
    hear_talk();
    follow_place(false);
    follow_battle();
    if (!g_admin_sprite && waits() && (in_transporter || !is_mode("transporter"))) {
        if (!calm_since) calm_since = now;
        if (now - calm_since >= CALM_MS && !calm) { aim(); calm = step.over = true; }
    } else if (!calm) calm_since = 0;
    if (now - written_at >= WRITE_MS) { written_at = now; write_tail(); }
}

int recorder_open(const char *file) {
    char head[400];
    if (!script_record_to(file)) return 0;
    records = true;
    settled = sprintf(head, "# Recorded with A Final Unity %s. See docs/playthrough.md: a recording is a beginning, not the finished test.\n"
                           "# The lines after a command tell what came of it. Add `expect` for what must be so, and `replay N` before a `save` for battles.\n"
                           "play on\nseed 1\n", trek_version);
    script_record(0, head, (int)settled, 0);
    person = phaser = difficulty = -1;
    step = Step();
    if (!script_running()) script_seed(1);
    return 1;
}
