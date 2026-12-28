/** @file player.cpp
 *  @brief The commands of a script that play the game (player.h).
 *
 *  The player looks at the game's windows, objects and crew to know what is on the screen, and acts as a player does: with the mouse and the
 *  keyboard.  It changes nothing in the game itself.  This file is compiled as the game's own files are (enums of one byte), so it must not
 *  use the structures of SDL or another system.
 *  @cflags -5s -ot -s */
#include <ctype.h>
#include <stdio.h>
#include "types.h"
#include "text.h"
#include "script.h"
#include "player.h"
#include "../layer.h"
#include "away.h"
#include "awayteam.h"
#include "bridge.h"
#include "astro.h"
#include "astro_codes.h"
#include "codes.h"
#include "hail.h"
#include "lists.h"
#include "newwins.h"
#include "object.h"
#include "object_codes.h"
#include "panel.h"
#include "classes.h"
#include "globals.h"
#include "combat.h"
#include "damage.h"
#include "units.h"
#include "space_env.h"
#include "engineering_env.h"
#include "space.h"
#include "tricord.h"
#include "tactical_controls.h"
#include "geoload.h"
#include "cpputils.h"

extern SHIPUNIT *g_player_systems;
extern ListNode *g_travel_history;
extern NewwinsWindow *g_bridge_course_windows[];
extern int g_reactor_warning_active, g_space_target_id;
extern byte g_weapons_armed;
extern NewwinsWindow g_main_window;
extern Sprite *g_admin_sprite;
extern NewwinsWindow *g_admin_panel;
extern int g_admin_slot;
extern char g_speech_text_enabled;
extern int g_ui_mode, g_course_pending, g_space_page, g_space_flags;
extern ListNode *g_delayed_actions;
extern AstroScreen g_astro_screen;
extern NewwinsButton *g_astro_warp_impulse_button;
extern long astro_open_course_panel(NewwinsWindow *window, WinInput *ev, WinInput *arg);
extern int astro_result_space(void);
extern int astro_engage_pressed(NewwinsButton *button, int item, int event);
extern int transprm_energize_bar_mouse(NewwinsWindow *window, WinHandler *control, WinInput *event);
extern int adminmnu_select_slot_save(void), adminmnu_select_game_load(void);

enum { ROOM_LAST_LINE = 399, SETTLED_MS = 400, TALK_MS = 250, CHOICE_MS = 200, SLOTS = 6, SLOT_LINE = 21, SLOT_TOP = 0x12, DOOR_MS = 2500, ACTION_MS = 1500, KEY_MS = 400, MODE_MS = 15000, STALE_MS = 6000, AIM_MS = 9000, AIM_TRIES = 8, OTHER_AFTER = 2, AIM_LAST_MS = 90000, BATTLE_OVER_MS = 8000, STRANDED_MS = 30000, MENU_LOOKS = 150, KEY_LOOKS = 12, NOTHING_X = 200, NOTHING_Y = 409, TRAVEL_WARP = 9 };
const int GET_TRIES = 3;
const int CREW = 9;             /* ids below it are the away team's */
/** Whom `talk` addresses, and whether anyone but the team's own idle chatter spoke since. */
static int asked = -1;
static bool answered;
/** What was spoken since the last `said` that came true. */
static List<Text> spoken;
enum { DEFAULT_PATIENCE_MS = 180000, BATTLE_PATIENCE_MS = 900000, SLIDER_X = 0x1a0, SLIDER_STEP = 13, SLIDER_ROW_CENTRE = 0x19a, LAST_CREW = 0x10, LONGEST_JOURNEY = 6000 };

typedef List<NewwinsWindow *> Windows;

static unsigned milliseconds(void) { return script_milliseconds(); }
static int least(int a, int b) { return a < b ? a : b; }
static int most(int a, int b) { return a > b ? a : b; }
static int centre_x(const WindowRect &r) { return (r.left + r.right) / 2; }
static int centre_y(const WindowRect &r) { return (r.top + r.bottom) / 2; }

/** Compares without a difference between large and small letters. */
static bool same_letters(const char *text, const char *part, int count) {
    for (int i = 0; i < count; i++) if (tolower((unsigned char)text[i]) != tolower((unsigned char)part[i])) return 0;
    return 1;
}
static bool same(const Text &text, const Text &other) { return text.size() == other.size() && same_letters(text.c_str(), other.c_str(), text.size()); }
static bool contains(const Text &text, const Text &part) {
    for (int i = 0; i + part.size() <= text.size(); i++) if (same_letters(text.c_str() + i, part.c_str(), part.size())) return 1;
    return 0;
}

/* ---- the windows ---- */

/** The windows that a click can reach, in the order in which newwins_dispatch offers it to them. */
static void collect(NewwinsWindow *window, Windows &found) {
    for (; window; window = window->next) {
        if (!(window->flags & WIN_DISABLED)) {
            found.push_back(window);
            collect(window->child, found);
            if (window->flags & WIN_MODAL) return;
        }
    }
}
static Windows reachable(void) {
    Windows found;
    collect(g_main_window.child, found);
    return found;
}
static WinHandler *handler_of(NewwinsWindow *window, int event, const void *callback) {
    for (int i = 0; i < window->handler_count; i++)
        if (window->handlers[i].event == event && window->handlers[i].callback == callback) return &window->handlers[i];
    return 0;
}
/** The first window whose click goes to `callback`, or a button that calls it. */
static NewwinsWindow *window_for(const void *callback, int event = WIN_PRESS) {
    Windows windows = reachable();
    for (int i = 0; i < windows.size(); i++) {
        if (handler_of(windows[i], event, callback)) return windows[i];
        WinHandler *button = handler_of(windows[i], WIN_PRESS, (const void *)newwins_button_press);
        if (button && button->arg == (intptr)callback) return windows[i];
    }
    return 0;
}

struct Choice {
    NewwinsWindow *window;
    Text text;
    ScrollTextWindow *list;
    int number;
    Choice() { window = 0; list = 0; number = 0; }
    Choice(NewwinsWindow *window_, const char *text_, ScrollTextWindow *list_, int number_) : text(text_) { window = window_; list = list_; number = number_; }
};

/** What the player can choose now: rows of a menu, buttons of a question, paragraphs of a list. */
static List<Choice> choices(void) {
    List<Choice> found;
    Windows windows = reachable();
    for (int i = 0; i < windows.size(); i++) {
        WinHandler *press = handler_of(windows[i], WIN_PRESS, (const void *)newwins_return_arg);
        if (!press) {
            if (!handler_of(windows[i], WIN_DRAW, (const void *)newwins_scroll_draw)) continue;
            ScrollTextWindow *list = (ScrollTextWindow *)windows[i]->parent;
            if (!(list->flags & WIN_OPAQUE)) continue;      /* its destructor waits for the keyboard: the paragraphs are gone */
            for (int number = 0; number < list->count; number++) {
                Choice choice(0, "", list, number);
                for (char **line = list->paragraphs[number]; *line; line++) { if (!choice.text.empty()) choice.text.add(" "); choice.text.add(*line); }
                for (NewwinsWindow *child = list->text_window->child; child; child = child->next) {
                    WinHandler *row = handler_of(child, WIN_PRESS, (const void *)newwins_return_arg);
                    if (row && row->arg == number) choice.window = child;
                }
                found.push_back(choice);
            }
            return found;
        }
        WinHandler *label = handler_of(windows[i], WIN_DRAW, (const void *)newwins_popup_draw_row);
        if (!label) label = handler_of(windows[i], WIN_DRAW, (const void *)newwins_draw_answer);
        if (label) found.push_back(Choice(windows[i], (const char *)label->arg, 0, found.size()));
    }
    return found;
}
static TalkWindow *talk_box(void) {
    Windows windows = reachable();
    for (int i = 0; i < windows.size(); i++) {
        WinHandler *press = handler_of(windows[i], WIN_PRESS, (const void *)newwins_dialog_event);
        if (!press) continue;
        TalkWindow *talk = (TalkWindow *)press->arg;
        if (talk->lines) return talk;       /* else it is just closing */
    }
    return 0;
}

/* ---- where the game is ---- */

static AstroPoint wanted;                  /* where the ship is going, or was when something stopped it */
static bool travelled;
static bool engines_out;                   /* the star map refused the course, because the engines were out */
static bool there(void) {
    const AstroPoint &here = g_ast_stat->current_space;
    return !travelled || (here.x == wanted.x && here.y == wanted.y && here.z == wanted.z);
}

static const char *mode(void) {
    if (g_admin_sprite) return "admin";
    if (!choices().empty()) return "choice";
    if (talk_box()) return "talk";
    if (window_for((const void *)awayteam_handle_action_event)) return "away";
    if (window_for((const void *)bridge_room_empty)) return "bridge";
    if (window_for((const void *)astro_engage_pressed)) return "astro";
    if (window_for((const void *)transprm_energize_bar_mouse)) return "transporter";
    if (!g_main_window.child && g_ui_mode == SCREEN_TACTICAL) return "tactical";
    if (!g_main_window.child && g_ui_mode == SCREEN_ENGINEERING) return "engineering";
    return "busy";
}
static bool is_mode(const char *name) { return strcmp(mode(), name) == 0; }

static bool crew_walks(void) {
    for (ListNode *node = g_vmstate->awayTeam; node; node = node->next) {
        Object *member = (Object *)node->data;
        if (member->screen == g_vmstate->screen && member->sprite && member->id == g_away_person && member->sprite->has_path()) return true;
    }
    return false;
}
/** The kinds of a pending hail without words that bridge_dispatch_pending takes.  Any other stays for good and means nothing there. */
static bool bridge_acts_on(int hail_type) {
    return hail_type == HAIL_TO_TACTICAL || hail_type == HAIL_NEXT_BATTLE || hail_type == HAIL_SHIPS_WARP_OUT || hail_type == HAIL_SET_TRIGGER;
}
/** The game waits for the player. */
static bool waits(void) {
    static unsigned since, stands;
    bool quiet = false;
    if (is_mode("away")) {
        /* an action that waits for a walk stays behind when talk ends the walk; a player clicks again */
        if (crew_walks() || !g_delayed_actions || !stands) stands = milliseconds();
        quiet = !crew_walks() && !object_queue_nonempty() && (!g_delayed_actions || milliseconds() - stands > STALE_MS);
    }
    else if (is_mode("bridge")) quiet = g_pending_hail.conversation == -1 && !bridge_acts_on(g_pending_hail.type) && !g_course_pending;
    else if (is_mode("transporter") || is_mode("astro") || is_mode("tactical")) quiet = true;
    unsigned now = milliseconds();
    if (!quiet) { since = 0; return false; }
    if (!since) since = now;
    return now - since >= SETTLED_MS;
}

/* ---- the mouse ---- */

/** A click, drag or key of several steps: one step a frame or more. */
struct Move { int what; int x, y; Text key; int frames; };
enum { MOVE_TO, BUTTON_DOWN, BUTTON_UP, KEY_DOWN, KEY_UP, PAUSE };
static List<Move> moves;
static int move_at;
static int frames_left;

static void add(int what, int x, int y, const char *key = "", int frames = 4) {
    Move move;
    move.what = what;
    move.x = x;
    move.y = y;
    move.key = key;
    move.frames = frames;
    moves.push_back(move);
}
static void click(int x, int y) { add(MOVE_TO, x, y); add(BUTTON_DOWN, x, y); add(BUTTON_UP, x, y); }
static void click(NewwinsWindow *window) { click(centre_x(window->rect), centre_y(window->rect)); }
static void drag(int x, int y, int to_x, int to_y) {
    add(MOVE_TO, x, y);
    add(BUTTON_DOWN, x, y);
    for (int step = 1; step <= 4; step++) add(MOVE_TO, x + (to_x - x) * step / 4, y + (to_y - y) * step / 4);
    add(BUTTON_UP, to_x, to_y);
}
static void pause(int ms) { add(PAUSE, 0, 0, "", ms * 60 / 1000); }
static void press_key(const char *key) { add(KEY_DOWN, 0, 0, key); add(KEY_UP, 0, 0, key); }

/** The talk box that the waiting click is to close.  It may close by itself first, and the click would go to what is behind it. */
static const TalkWindow *box_to_close = 0;
static bool menu_only = false;         /* the click is for the admin menu */
static const void *button_only = 0;    /* the click is for the button with this handler */
/** What the click was meant for has gone: it would hit what is behind. */
static bool target_gone(void) {
    return (box_to_close && talk_box() != box_to_close) || (menu_only && !g_admin_sprite) || (button_only && !window_for(button_only));
}

/** Makes the moves that wait; false when there are none left. */
static bool moving(void) {
    if (frames_left > 0) { frames_left--; return true; }
    if (move_at < moves.size() && moves[move_at].what == BUTTON_DOWN && target_gone()) move_at = moves.size();
    if (move_at == moves.size()) { moves.clear(); move_at = 0; box_to_close = 0; menu_only = false; button_only = 0; return false; }
    Move move = moves[move_at++];
    switch (move.what) {
    case MOVE_TO: script_mouse(move.x, move.y); break;
    case BUTTON_DOWN: script_button(LEFT_BUTTON, true, move.x, move.y); break;
    case BUTTON_UP: script_button(LEFT_BUTTON, false, move.x, move.y); break;
    case KEY_DOWN: script_key(move.key.c_str(), true); break;
    case KEY_UP: script_key(move.key.c_str(), false); break;
    }
    frames_left = move.frames;
    return true;
}

/* ---- the answers ---- */

struct Wish { Text text; bool once; };
static Wish wish_for(const Text &text, bool once) {
    Wish wish;
    wish.text = text;
    wish.once = once;
    return wish;
}
static List<Wish> wishes, refusals;
static List<Text> chosen;
enum { SAVE_SLOTS = 10 };
static List<Wish> kept_wishes[SAVE_SLOTS], kept_refusals[SAVE_SLOTS];       /* as they were at the last `save` in this slot */
static bool automatic, verbose;
static unsigned dialog_since;
static const void *last_dialog;
static Text last_said;

static int times_chosen(const Text &text) {
    int count = 0;
    for (int i = 0; i < chosen.size(); i++) count += chosen[i].is(text.c_str());
    return count;
}
static bool refused(const Text &text) {
    for (int i = 0; i < refusals.size(); i++) if (contains(text, refusals[i].text)) return true;
    return false;
}
/** The wish that was made last, else the choice that was made least often, the first of these. */
static int choose(const List<Choice> &list) {
    for (int wish = wishes.size() - 1; wish >= 0; wish--)
        for (int i = 0; i < list.size(); i++)
            if (contains(list[i].text, wishes[wish].text)) {
                if (wishes[wish].once) wishes.erase(wish, 1);
                return (int)i;
            }
    int best = -1;
    for (int i = 0; i < list.size(); i++)
        if (!refused(list[i].text) && (best < 0 || times_chosen(list[i].text) < times_chosen(list[best].text))) best = (int)i;
    return best < 0 ? 0 : best;
}

static void show(NewwinsWindow *backdrop_free, const Choice &choice) {
    (void)backdrop_free;
    if (choice.window) { click(choice.window); return; }
    /* the paragraph is not on the screen: scroll to it, and look again */
    click(choice.list->first_paragraph > choice.number ? (NewwinsWindow *)choice.list->up_button : (NewwinsWindow *)choice.list->down_button);
}

/** Closes talk boxes and answers questions.  Returns true while there is one. */
static bool converse(void) {
    static int waiting_choice = -1;
    List<Choice> list = choices();
    TalkWindow *talk = list.empty() ? talk_box() : 0;
    const void *dialog = talk ? (const void *)talk : list.empty() ? 0 : (const void *)(list[0].list ? (void *)list[0].list : (void *)list[0].window);
    Text said;
    if (talk) for (char **line = talk->lines; line && *line; line++) { if (!said.empty()) said.add(" "); said.add(*line); }
    for (int i = 0; i < list.size(); i++) { said.add("|"); said.add(list[i].text.c_str()); }
    unsigned now = milliseconds();
    if (dialog != last_dialog || !said.is(last_said.c_str())) {
        last_dialog = dialog;
        last_said = said;
        dialog_since = now;
        waiting_choice = -1;
        if (talk) {
            Object *speaker = talk->speaker >= 0 ? object_find_loaded(talk->speaker) : 0;
            script_print("  %s: %s\n", speaker ? speaker->name : "-", said.c_str());
            spoken.push_back(said);
            if (speaker && (speaker->id >= CREW || speaker->id == asked)) answered = true;
        }
    }
    if (!dialog) {
        static unsigned shown;
        NewwinsWindow *resume = window_for((const void *)tricord_result_close);
        if (!resume) { shown = 0; return false; }
        if (!shown) shown = now;
        if (now - shown > ACTION_MS) { shown = now; button_only = (const void *)tricord_result_close; click(resume); }        /* a reading of the tricorder */
        return true;
    }
    if (talk) {
        if (now - dialog_since < TALK_MS) return true;
        dialog_since = now;
        box_to_close = talk;
        click(centre_x(talk->rect), centre_y(talk->rect));
        return true;
    }
    if (now - dialog_since < CHOICE_MS) return true;
    if (waiting_choice < 0) {
        waiting_choice = choose(list);
        answered = true;
        for (int i = 0; i < list.size(); i++) script_print("  %c %s\n", (int)i == waiting_choice ? '>' : ' ', list[i].text.c_str());
        chosen.push_back(list[waiting_choice].text);
    }
    dialog_since = now;
    show(0, list[waiting_choice]);
    return true;
}

/* ---- objects ---- */

static Object *named(ListNode *list, const Text &name) {
    for (; list; list = list->next) if (same(((Object *)list->data)->name, name)) return (Object *)list->data;
    return 0;
}
/** An object by its number in hex, or by the name of one that is here. */
static Object *object_called(const Text &name) {
    char *end;
    long id = strtol(name.c_str(), &end, 16);
    if (*end == 0 && !name.empty() && name.size() >= 5) return object_find_loaded(id);
    Object *object = named(g_vmstate->lists[L_ON_SCREEN], name);
    if (!object) object = named(g_vmstate->awayTeam, name);
    if (!object) object = named(g_vmstate->stunnedCrew, name);
    if (!object) object = named(g_vmstate->lists[L_STUNNED], name);
    if (!object) object = named(g_vmstate->lists[L_INVENTORY], name);
    return object;
}
static int item_place(int id) {
    for (int i = 0; i < g_away_items_used; i++) if (g_away_items[i].id == id) return i;
    return -1;
}

/** A point of the room where a click finds the object, nearest to its middle. */
static bool point_of(Object *object, int *x, int *y) {
    int left, top, right, bottom, best = -1;
    if (!object->sprite) return false;
    if (object->universe.x != -1 && object->universe.y != -1) {
        left = object->universe.x; top = object->universe.y;
        right = left + object->width - 1; bottom = top + object->height - 1;
    } else {
        left = object->sprite->rect.left; top = object->sprite->rect.top;
        right = object->sprite->rect.right; bottom = object->sprite->rect.bottom;
    }
    int middle_x = (left + right) / 2, middle_y = (top + bottom) / 2, step = most(1, least(right - left, bottom - top) / 24);
    for (int py = most(top, 0); py <= least(bottom, (int)ROOM_LAST_LINE); py += step)
        for (int px = most(left, 0); px <= least(right, 639); px += step) {
            WinInput where;
            memset(&where, 0, sizeof where);
            where.x = px;
            where.y = py;
            if (awayteam_pick_object(&where) != object) continue;
            int distance = abs(px - middle_x) + abs(py - middle_y);
            if (best < 0 || distance < best) { best = distance; *x = px; *y = py; }
        }
    return best >= 0;
}

/* ---- what the script asks for ---- */

static List<Text> words(const Text &text) {
    List<Text> found;
    Text one;
    bool quoted = false;
    for (int i = 0; i <= text.size(); i++) {
        char c = i < text.size() ? text.at(i) : ' ';
        if (c == '"') { quoted = !quoted; continue; }
        if (isspace((unsigned char)c) && !quoted) { if (!one.empty()) found.push_back(one); one.clear(); }
        else one.add(c);
    }
    return found;
}
static Text nth(const List<Text> &list, int i) { return i < list.size() ? list[i] : Text(); }
static int hex(const Text &text) { return (int)strtol(text.c_str(), 0, 16); }

/** The other ship in the battle whose name contains this. */
static CombatShip *ship_called(const Text &name) {
    for (int i = 0; is_mode("tactical") && g_combat_state && i < 8; i++) {
        CombatShip *ship = g_combat_state->ships[i];
        if (ship && ship != g_combat_state->player && !ship->destroyed && contains(ship->name, name)) return ship;
    }
    return 0;
}

static bool in_list(ListNode *list, int id) {
    for (; list; list = list->next) if (((Object *)list->data)->id == id) return true;
    return false;
}
/** A line with this text was spoken; the lines up to it count only once. */
static bool was_said(const Text &text) {
    for (int i = 0; i < spoken.size(); i++) if (contains(spoken[i], text)) { spoken.erase(0, i + 1); return true; }
    return false;
}
/** `mode NAME`, `world WW [SS]`, `state ID N`, `active ID`, `gone ID`, `have ID`, `here ID`, `crew ID`, `quiet`, `beam WW` (a place to beam down to), `said "TEXT"`, each after `not` for its opposite. */
static Text unknown_condition;
static bool holds(List<Text> test) {
    if (nth(test, 0).is("not")) { test.erase(0, 1); return !holds(test); }
    Text what = nth(test, 0);
    int id = hex(nth(test, 1));
    Object *object = 0;
    if (what.is("mode")) return is_mode(nth(test, 1).c_str());
    if (what.is("world")) return g_vmstate->world == id && (test.size() < 3 || g_vmstate->screen == hex(nth(test, 2)));
    if (what.is("quiet")) return waits();
    if (what.is("enemy")) return ship_called(nth(test, 1)) != 0;
    if (what.is("said")) return was_said(nth(test, 1));
    if (what.is("arrived")) return is_mode("bridge") && g_ast_stat && !g_ast_stat->moving && there();
    if (what.is("won")) return g_vmstate->screen == SCREEN_ENDING && g_vmstate->nextEntrance == ENDING_CREDITS;
    if (what.is("beam")) return g_vmstate->beamWorld == id;
    if (what.is("have")) return item_place(id) >= 0;
    if (what.is("crew")) return in_list(g_vmstate->awayTeam, id);
    if (what.is("here")) return in_list(g_vmstate->lists[L_ON_SCREEN], id);
    object = object_find(id);
    if (what.is("state")) return object && object->state == atoi(nth(test, 2).c_str());
    if (what.is("active")) return object && (object->flags.packed & OBJ_ACTIVE);
    if (what.is("gone")) return !object || !(object->flags.packed & OBJ_ACTIVE);
    unknown_condition = what;
    return true;
}

/** Presses the Bridge button of the battle's screen.  The Hail button is in its place while the story does not let the player go,
 *  and may have to be answered: a beaten captain calls. */
enum { CONTROL_OTHER_STATION = 1 };     /* Engineering here, Tactical there */
static void press_panel(const Panel &panel, int control) {
    if (!panel.items) return;
    PanelItem &item = panel.items[control];
    click((item.left + item.right) / 2, (item.top + item.bottom) / 2);
}
static void press_bridge(void) { if (g_space_env) press_panel(g_space_env->panels[g_space_page], CONTROL_CLOSE); }
/** The other ships that can still fight. */
static int other_ships(void) {
    int count = 0;
    for (int i = 0; g_combat_state && i < 8; i++) {
        CombatShip *ship = g_combat_state->ships[i];
        if (ship && ship != g_combat_state->player && ship->ship_class != SHIP_PROBE && !ship->destroyed && !(ship->flags & (SHIP_DISABLED | SHIP_BLOWN_UP))) count++;
    }
    return count;
}
/** No other ship is there at all, but the story holds the player: a battle that was won and left at warp has no enemy the next time
 *  (docs/engine/original-bugs.md). */
static bool empty_battle(void) { return g_combat_state->ship_count <= 1 && g_fight_on; }
/** Goes back to the bridge when a battle is over: they begin at any time during the war. */
static void end_battle(void) {
    static unsigned since;
    bool engineering = is_mode("engineering") && g_engineering_env && (g_space_flags & ENGINEERING_FROM_TACTICAL);
    if (!(engineering || is_mode("tactical")) || !g_combat_state || !g_combat_state->player || other_ships()) { since = 0; return; }
    if (!since) since = milliseconds();
    if (milliseconds() - since < BATTLE_OVER_MS) return;
    since = 0;
    /* A look at Engineering and back lets the player go. */
    if (engineering) press_panel(g_engineering_env->panels[0], CONTROL_OTHER_STATION);
    else if (empty_battle()) press_panel(g_space_env->panels[g_space_page], CONTROL_OTHER_STATION);
    else press_bridge();
}
static void print_object(Object *object, const char *list) {
    int x = -1, y = -1;
    bool seen = object->sprite && point_of(object, &x, &y);
    script_print("  %-5s %06x %-20s state %d flags %04x walk %d exit %d at %d,%d%s\n", list, object->id, object->name, object->state,
           (unsigned)object->flags.packed & 0xffff, object->walkType, object->exitFlags, seen ? x : object->x, seen ? y : object->y, seen ? "" : object->sprite ? " (hidden)" : " (no picture)");
}
void player_describe(char *out, int size) {
    Text said;
    if (!g_vmstate) { sprintf(out, "0\tbusy\t0\t0\t"); return; }
    List<Choice> list = choices();
    TalkWindow *talk = list.empty() ? talk_box() : 0;
    if (talk) for (char **line = talk->lines; *line; line++) { if (!said.empty()) said.add(" "); said.add(*line); }
    for (int i = 0; i < list.size(); i++) { said.add("|"); said.add(list[i].text.c_str()); }
    sprintf(out, "%d\t%s\t%x\t%x\t", g_ui_mode, mode(), g_vmstate->world, g_vmstate->screen);
    int at = (int)strlen(out);
    for (int i = 0; i < said.size() && at < size - 1; i++) out[at++] = (unsigned char)said.at(i) < ' ' ? ' ' : said.at(i);
    out[at] = 0;
}

static void print_state(void) {
    if (is_mode("tactical") && g_combat_state) {
        script_print("  battle %x: %d other ships can fight, %s\n", g_space_target_id, other_ships(), g_fight_on ? "the story holds the player" : "the player may leave");
        for (int i = 0; i < 8; i++)
            if (g_combat_state->ships[i]) {
                CombatShip *ship = g_combat_state->ships[i];
                script_print("  ship  %-16s strength %d of %d flags %07x%s%s%s\n", ship->name, ship->strength, ship->max_strength, ship->flags, ship->destroyed ? " destroyed" : "",
                       ship->flags & SHIP_DISABLED ? " disabled" : "", ship == g_combat_state->player ? " (the player)" : ship == g_combat_state->player->target ? " (the target)" : "");
            }
    }
    if (g_ast_stat && is_mode("bridge")) {
        const AstroPoint &here = g_ast_stat->current_space, &there = g_ast_stat->destination_space;
        script_print("  ship at %ld %ld %ld, %s %ld %ld %ld\n", here.x, here.y, here.z, g_ast_stat->moving ? "on the way to" : "stopped, last course", there.x, there.y, there.z);
        if (g_ast_stat->moving) script_print("  warp %d.%02d, the journey takes %d seconds\n", (int)g_ast_stat->speed / 100, (int)g_ast_stat->speed % 100, (int)g_ast_stat->journey_total);
    }
    if (g_player_systems && !is_mode("away")) {
        const ShipPower &power = g_player_systems->power;
        script_print("  engines give warp %d.%02d; reserve %d, reactors %d and %d, %d torpedoes\n", 1 + damage_propulsion_rating(0) / 10, damage_propulsion_rating(0) % 10 * 10,
               power.reserve, power.reactors[0].delta, power.reactors[1].delta, power.torpedoes);
        for (unsigned i = 0; i < g_player_systems->unit_count; i++) {
            const EngineeringUnit &unit = g_player_systems->units[i];
            if (unit.damage || (unit.power < unit.max_power && i >= ENT_PORT_WARP))
                script_print("  unit  %-24s power %d of %d (set to %d, asked %d) damage %d of %d\n", unit.name, unit.power, unit.max_power, unit.power_setting, unit.requested_power, unit.damage, unit.damage_capacity);
        }
    }
    script_print("[%.1f s] mode %s world %x screen %x person %d phaser %d page %d items from %d verb %d holding %x\n", milliseconds() / 1000.0, mode(), g_vmstate->world, g_vmstate->screen,
           g_away_person, g_vmstate->phaserSetting, g_space_page,
           g_away_first_item, g_away_verb, g_away_selected_item ? g_away_selected_item->id : 0);
    if (g_vmstate->world == WORLD_ENTERPRISE || !g_away_screen_window) return;
    if (crew_walks() || object_queue_nonempty() || g_delayed_actions)
        script_print("  waits for:%s%s%s\n", crew_walks() ? " a walk" : "", object_queue_nonempty() ? " the queue" : "", g_delayed_actions ? " delayed actions" : "");
    for (ListNode *node = g_vmstate->awayTeam; node; node = node->next) {
        Object *member = (Object *)node->data;
        script_print("  crew  %d %s health %d at %d,%d screen %x\n", member->id, member->name, member->phaser ? member->phaser->health : -1, member->x, member->y, member->screen);
    }
    for (ListNode *node = g_vmstate->stunnedCrew; node; node = node->next) print_object((Object *)node->data, "down");
    for (int i = 0; i < g_away_items_used; i++) {
        Object *item = object_find(g_away_items[i].id);
        script_print("  item  %06x %s\n", g_away_items[i].id, item ? item->name : "?");
    }
    for (ListNode *node = g_vmstate->lists[L_ON_SCREEN]; node; node = node->next) print_object((Object *)node->data, "here");
}

/** One command may take several turns; `stage` counts them. */
static int stage;
static unsigned started;
static bool map_command;                   /* the last command works with the star map */
static int tries;
static Text problem;

static PlayerResult fail(const Text &why, const char *more = "") { problem = why; problem.add(more); return PLAYER_FAILED; }

static void choose_verb(const char *key) { if (window_for((const void *)awayteam_key, WIN_KEY)) press_key(key); }

/** Brings an item of the inventory into view; true when it is. */
static bool show_item(int place) {
    if (place < g_away_first_item) { click(g_away_scroll_up); pause(KEY_MS); return false; }
    if (place >= g_away_first_item + SLOTS) { click(g_away_scroll_down); pause(KEY_MS); return false; }
    return true;
}

/** look, walk, talk, use, get: VERB OBJECT; use ITEM on OBJECT. With `=> CONDITION` at the end it is repeated until that holds. */
static PlayerResult act(const Text &verb, List<Text> list) {
    List<Text> aim;
    for (int i = 0; i < list.size(); i++) if (list[i].is("=>")) {
        for (int at = i + 1; at < list.size(); at++) aim.push_back(list[at]);
        list.cut(i);
    }
    if (!aim.empty() && holds(aim)) return PLAYER_DONE;
    if (stage == 4 && is_mode("bridge")) return PLAYER_DONE;        /* the team was beamed up */
    if (!is_mode("away")) return PLAYER_BUSY;
    Text item_name, name = nth(list, 0);
    for (int i = 1; i + 1 < list.size(); i++) if (list[i].is("on")) { item_name = nth(list, 0); name = list[i + 1]; }
    if (stage == 0) {
        if (!waits()) return PLAYER_BUSY;
        int wanted = verb.is("look") ? VERB_LOOK : verb.is("walk") ? VERB_WALK : verb.is("talk") ? VERB_TALK : VERB_USE;
        if (g_away_verb != wanted || g_away_selected_item) {      /* the game drops keys that come too fast */
            const char *keys[4];
            keys[VERB_LOOK] = "L"; keys[VERB_WALK] = "W"; keys[VERB_TALK] = "T"; keys[VERB_USE] = "U";
            if (g_vmstate->startup.no_walking && wanted == VERB_WALK) return fail("nobody walks here");
            choose_verb(keys[wanted]);
            pause(KEY_MS);
            return PLAYER_BUSY;
        }
        stage = item_name.empty() ? 2 : 1;
        return PLAYER_BUSY;
    }
    if (stage == 1) {
        Object *item = object_called(item_name);
        int place = item ? item_place(item->id) : -1;
        if (place < 0 && tries && milliseconds() - started < AIM_LAST_MS) return PLAYER_BUSY;      /* used up: the result takes its time */
        if (place < 0) return fail("the team does not have ", item_name.c_str());
        if (!show_item(place)) return PLAYER_BUSY;
        if (g_away_selected_item && g_away_selected_item->id == item->id) { stage = 2; return PLAYER_BUSY; }
        click(g_away_item_windows[place - g_away_first_item]);
        pause(KEY_MS);
        return PLAYER_BUSY;
    }
    if (stage == 2) {
        int x, y;
        if (verb.is("walk") && isdigit((unsigned char)name.at(0)) && list.size() == 2 && name.size() < 4) {
            click(atoi(name.c_str()), atoi(list[1].c_str()));
            stage = 3;
            return PLAYER_BUSY;
        }
        Object *object = object_called(name);
        if (object) {
            if (!verb.is("get") && item_place(object->id) >= 0) {       /* something in the inventory */
                if (!show_item(item_place(object->id))) return PLAYER_BUSY;
                click(g_away_item_windows[item_place(object->id) - g_away_first_item]);
                stage = 3;
                return PLAYER_BUSY;
            }
            if (point_of(object, &x, &y)) {
                if (verb.is("get")) drag(x, y, centre_x(g_away_item_windows[2]->rect), centre_y(g_away_item_windows[2]->rect));
                else click(x, y);
                asked = object->id;
                answered = false;
                stage = 3;
                return PLAYER_BUSY;
            }
        }
        /* it may still have to appear, or someone stands before it */
        if (milliseconds() - started > 20000) return fail(name, " cannot be clicked");
        return PLAYER_BUSY;
    }
    static unsigned acted;
    if (stage == 3) { acted = milliseconds(); stage = 4; }
    if (milliseconds() - acted < ACTION_MS) return PLAYER_BUSY;      /* whom it is about turns round first */
    if (!waits()) { if (!aim.empty()) acted = milliseconds() - ACTION_MS; return PLAYER_BUSY; }
    if (!aim.empty()) {
        if (milliseconds() - acted < AIM_MS) return PLAYER_BUSY;
        if (tries++ >= AIM_TRIES) return fail("it does not have the wanted result");
        if (tries > OTHER_AFTER) press_key("Space");       /* the way may be blocked for this member: the next one tries it */
        stage = 0;
        started = milliseconds();
        return PLAYER_BUSY;
    }
    if (verb.is("talk") && !answered && tries++ < GET_TRIES) { stage = 0; return PLAYER_BUSY; }
    if (verb.is("get") && tries++ < GET_TRIES) {                      /* the game forgets it when someone starts to talk */
        Object *object = object_called(name);
        if (object && item_place(object->id) < 0 && in_list(g_vmstate->lists[L_ON_SCREEN], object->id)) { stage = 0; return PLAYER_BUSY; }
    }
    return PLAYER_DONE;
}

static PlayerResult set_phaser(int row) {
    if (!is_mode("away")) return PLAYER_BUSY;
    if (stage++ == 0) { click(SLIDER_X + row * SLIDER_STEP, SLIDER_ROW_CENTRE); return PLAYER_BUSY; }
    return PLAYER_DONE;
}

/** A place of the bridge by its label. */
static PlayerResult bridge_place(const Text &label) {
    struct Hotspot { char *label; };
    if (!is_mode("bridge")) {
        if (stage) return PLAYER_DONE;
        /* the star map was left open */
        NewwinsWindow *leave = window_for((const void *)astro_result_space);
        if (leave && milliseconds() - started > MODE_MS) { click(leave); started = milliseconds(); }
        return PLAYER_BUSY;
    }
    if (stage == 0) {
        if (!waits()) return PLAYER_BUSY;
        Windows windows = reachable();
        for (int i = 0; i < windows.size(); i++) {
            WinHandler *press = handler_of(windows[i], WIN_PRESS, (const void *)bridge_room_empty);
            if (press && contains(((Hotspot *)press->arg)->label, label)) { click(windows[i]); stage = 1; return PLAYER_BUSY; }
        }
        /* the viewscreen covers the bridge */
        NewwinsWindow *view = window_for((const void *)bridge_toggle_viewscreen);
        if (!view || milliseconds() - started > MODE_MS) return fail("no place on the bridge is called ", label.c_str());
        click(view);
        pause(DOOR_MS);
        return PLAYER_BUSY;
    }
    return milliseconds() - started > DOOR_MS && waits() ? PLAYER_DONE : PLAYER_BUSY;
}

/** `save N`, `load N`: the admin menu, slot 1 to 9. */
static PlayerResult admin(bool saving, int slot) {
    static int looks;       /* since the slot was pressed; not the time, which runs on at a high speed while the file is written */
    if (stage == 0) {
        if (g_admin_sprite) { stage = 1; return PLAYER_BUSY; }      /* the game starts with the menu when there are saved games */
        if (!waits() || !(is_mode("away") || is_mode("bridge"))) return PLAYER_BUSY;
        press_key("Escape");
        stage = 1;
        return PLAYER_BUSY;
    }
    if (!g_admin_sprite) {
        if (stage < 3 && waits() && milliseconds() - started > DOOR_MS) { stage = 0; started = milliseconds(); }     /* the key was lost */
        return stage >= 3 ? PLAYER_DONE : PLAYER_BUSY;
    }
    if (stage == 1) {
        NewwinsWindow *button = window_for(saving ? (const void *)adminmnu_select_slot_save : (const void *)adminmnu_select_game_load);
        if (!button) return fail("the menu does not offer it");
        menu_only = true;
        click(button);
        stage = 2;
        return PLAYER_BUSY;
    }
    if (stage == 2) {
        menu_only = true;
        click(centre_x(g_admin_panel->rect), g_admin_panel->rect.top + SLOT_TOP + (slot - 1) * SLOT_LINE + SLOT_LINE / 2);
        stage = 3;
        looks = 0;
    } else if (stage == 3 && saving && g_admin_slot == slot - 1 && ++looks > KEY_LOOKS) {      /* not before the menu has the click */
        add(MOVE_TO, NOTHING_X, NOTHING_Y);     /* Return is a click for the room behind the menu, which gets it too */
        press_key("Return");
        stage = 4;
        looks = 0;
    } else if (++looks > MENU_LOOKS) {        /* a click came before the menu was ready */
        stage = 1;
    }
    return PLAYER_BUSY;
}

static PlayerResult engage(void) {
    if (stage == 0) {
        NewwinsWindow *button = window_for((const void *)astro_engage_pressed);
        if (!button) return PLAYER_BUSY;
        click(button);
        stage = 1;
        return PLAYER_BUSY;
    }
    if (is_mode("astro")) { if (milliseconds() - started > 20000) { stage = 0; started = milliseconds(); } return PLAYER_BUSY; }
    return PLAYER_DONE;
}

/** The most that the engines give now, in hundredths.  The star map's own number can be of the time when they were out. */
static int engine_warp(void) {
    return least(100 + damage_propulsion_rating(0) * 10, MAX_CRUISE_WARP);
}
/** Opens the star map, also in flight, and presses its arrow until the ship is set to this warp, or to the most that the engines give. */
static PlayerResult set_warp(double warp) {
    if (is_mode("bridge")) {
        if (bridge_place("Astrogation") == PLAYER_DONE) stage = 0;          /* somebody spoke, and the click was lost */
        return PLAYER_BUSY;
    }
    if (!is_mode("astro")) {
        NewwinsWindow *tab = window_for((const void *)astro_open_course_panel);
        if (tab) { click(tab); pause(KEY_MS); }
        return PLAYER_BUSY;
    }
    if (!g_astro_warp_impulse_button) return PLAYER_BUSY;
    if (g_astro_screen.warp >= warp * 100 || (g_astro_screen.warp >= g_astro_screen.max_warp && g_astro_screen.max_warp >= engine_warp())) return PLAYER_DONE;
    click(g_astro_warp_impulse_button);
    return PLAYER_BUSY;
}

/** Presses the arrow that brings a number of the chosen cell nearer to the wanted one; false when they are equal. */
static bool step_cell(long now, long wanted, int column) {
    enum { FIRST_COLUMN = 0xcd, COLUMN_WIDTH = 0x20, UP_ARROW = 0x182, DOWN_ARROW = 0x1cb };
    if (now == wanted) return false;
    click(FIRST_COLUMN + column * COLUMN_WIDTH, now < wanted ? UP_ARROW : DOWN_ARROW);
    pause(KEY_MS);
    return true;
}
static bool step_cells(const AstroPoint &now, const AstroPoint &wanted) {
    return step_cell(now.x, wanted.x, 0) || step_cell(now.y, wanted.y, 1) || step_cell(now.z, wanted.z, 2);
}
/** Chooses a point of the galaxy on the star map: the sector in the space view, then the cell in the sector view. */
static PlayerResult choose_point(const Text &text) {
    enum { SECTOR_CELLS = 20, VIEW_BUTTONS_X = 0x93, SPACE_BUTTON_Y = 0x187, SECTOR_BUTTON_Y = 0x1a7 };
    int x, y, z;
    if (sscanf(text.c_str(), "%d %d %d", &x, &y, &z) != 3) return fail("three numbers are needed");
    if (is_mode("bridge")) {
        if (bridge_place("Astrogation") == PLAYER_DONE) stage = 0;
        return PLAYER_BUSY;
    }
    if (!is_mode("astro")) {        /* "astro" is the map with its course panel */
        NewwinsWindow *tab = window_for((const void *)astro_open_course_panel);
        if (tab) { click(tab); pause(KEY_MS); }
        return PLAYER_BUSY;
    }
    if (!waits()) return PLAYER_BUSY;
    AstroPoint sector, cell;
    sector.x = x / SECTOR_CELLS; sector.y = y / SECTOR_CELLS; sector.z = z / SECTOR_CELLS;
    cell.x = x % SECTOR_CELLS; cell.y = y % SECTOR_CELLS; cell.z = z % SECTOR_CELLS;
    const AstroPoint &now = g_astro_screen.space_cell;
    bool here = now.x == sector.x && now.y == sector.y && now.z == sector.z;
    AstroView view = here ? ASTRO_VIEW_SECTOR : ASTRO_VIEW_SPACE;
    if (g_astro_screen.which_screen != view) {
        click(VIEW_BUTTONS_X, here ? SECTOR_BUTTON_Y : SPACE_BUTTON_Y);
        pause(KEY_MS);
        return PLAYER_BUSY;
    }
    return step_cells(here ? g_astro_screen.sector_cell : now, here ? cell : sector) ? PLAYER_BUSY : PLAYER_DONE;
}

/** Chooses a ship as the target, with the key for the next one. */
static bool aim_at(CombatShip *ship) {
    if (g_combat_state->target == ship) return true;
    press_key("Tab");
    pause(KEY_MS);
    return false;
}
static PlayerResult target(const Text &name) {
    CombatShip *ship = ship_called(name);
    return ship && aim_at(ship) ? PLAYER_DONE : PLAYER_BUSY;
}
/** Fires with everything at a ship, also at one that the crew would leave alone, until it is gone. */
static PlayerResult attack(const Text &name) {
    enum { SALVO_MS = 1500 };
    CombatShip *ship = ship_called(name);
    if (!ship) return stage ? PLAYER_DONE : PLAYER_BUSY;        /* it may still come */
    stage = 1;
    if (!g_space_env || !aim_at(ship)) return PLAYER_BUSY;
    if (!g_weapons_armed && g_space_page == SPACE_PAGE_OVERVIEW) press_panel(g_space_env->panels[g_space_page], CONTROL_WEAPONS);
    else press_panel(g_space_env->panels[g_space_page], CONTROL_FIRE_ALL);
    pause(SALVO_MS);
    return PLAYER_BUSY;
}

/** Leaves the battle's screen, whatever goes on there. */
static PlayerResult leave_battle(void) {
    if (!is_mode("tactical")) return PLAYER_DONE;
    if (stage++ == 0) press_bridge();
    if (stage > 120) stage = 0;
    return PLAYER_BUSY;
}

/** Puts the stage and the start of another command in the place of the running one's, and back. */
static void swap_command(int &other_stage, unsigned &other_started) {
    int kept_stage = stage;
    unsigned kept_started = started;
    stage = other_stage;
    started = other_started;
    other_stage = kept_stage;
    other_started = kept_started;
}
/** A damaged ship can stop on its way, or crawl on when the engines are repaired: after a while it is sent on, as a player would do.
 *  Returns true while it is at it. */
static bool resume_flight(void) {
    enum { RESUME_MS = 120000, CRAWL = 3 };
    static unsigned since;
    static int step, own_stage, engines;
    static unsigned own_started, begun;     /* of the step, which engage() can start again, and of the whole */
    if (!g_ast_stat) return false;
    if (g_ast_stat->moving) { wanted = g_ast_stat->destination_space; travelled = true; engines_out = false; }
    /* repairs go on everywhere but on the star map: wait on the bridge until the engines are as good as they get */
    int rating = g_player_systems ? damage_propulsion_rating(0) : 0;
    if (rating != engines) { engines = rating; since = 0; }
    if (step == 0) {
        bool crawls = g_ast_stat->moving && !g_ast_stat->impulse && g_ast_stat->speed * CRAWL < least(engine_warp(), TRAVEL_WARP * 100);
        if (!(travelled || engines_out) || (g_ast_stat->moving && !crawls) || !is_mode("bridge") || !waits()) { since = 0; return false; }
        if (engines == 0) { since = 0; return false; }
        if (!engines_out && there()) { travelled = false; return false; }
        if (!since) since = milliseconds();
        if (milliseconds() - since < STRANDED_MS) return false;
        script_print(crawls ? "-- the engines give more now: faster\n" : engines_out ? "-- the engines are repaired: engage\n" : "-- the ship has stopped on its way: engage\n");
        step = 1;
        own_stage = 0;
        own_started = begun = milliseconds();
    }
    if (milliseconds() - begun > RESUME_MS) { script_print("-- it doesn't leave\n"); step = 0; since = 0; engines_out = false; return false; }
    if (engines_out && step == 1 && is_mode("bridge")) {
        /* closing the star map lost the course: the last order's place is the first of the destinations at the bottom */
        if (waits() && g_travel_history && g_bridge_course_windows[0]) {
            script_print("-- set the course again: %s\n", ((TravelEntry *)g_travel_history->data)->name);
            click(g_bridge_course_windows[0]);
            pause(DOOR_MS);
        }
        return true;
    }
    swap_command(own_stage, own_started);
    PlayerResult result = step == 1 ? set_warp(TRAVEL_WARP) : engage();
    swap_command(own_stage, own_started);
    if (result == PLAYER_DONE) { step = step == 1 ? 2 : 0; own_stage = 0; own_started = milliseconds(); since = 0; }
    return true;
}

/** `bridge PLACE => CONDITION`: again and again, with the last `say`, because a battle or a hail can come between the click and its result. */
static Text last_say;
static PlayerResult bridge_until(const Text &label, const List<Text> &aim) {
    enum { AGAIN_MS = 60000, NO_RESULT_MS = 400000, PRESSES = 10 };
    static bool pressed;
    if (holds(aim)) { pressed = false; return PLAYER_DONE; }
    if (tries == 0) { pressed = false; tries = 1; }
    if (pressed) {
        unsigned waited = milliseconds() - started;
        if (waited > NO_RESULT_MS) return fail("it takes too long");
        if (waited < AGAIN_MS || !is_mode("bridge") || !waits()) return PLAYER_BUSY;
        if (++tries > PRESSES) return fail("it has no result");
        if (!last_say.empty()) wishes.push_back(wish_for(last_say, true));
        pressed = false;
        stage = 0;
        started = milliseconds();
    }
    PlayerResult result = bridge_place(label);
    if (result != PLAYER_DONE) return result;
    pressed = true;
    started = milliseconds();
    return PLAYER_BUSY;
}
static PlayerResult run(const Text &name, const Text &text) {
    List<Text> list = words(text);
    if (name.is("play")) { automatic = !nth(list, 0).is("off"); return PLAYER_DONE; }
    if (name.is("say")) last_say = text;
    if (name.is("say") || name.is("prefer")) { wishes.push_back(wish_for(text, name.is("say"))); return PLAYER_DONE; }
    if (name.is("refuse")) { refusals.push_back(wish_for(text, false)); return PLAYER_DONE; }
    if (name.is("forget")) { wishes.clear(); refusals.clear(); chosen.clear(); spoken.clear(); return PLAYER_DONE; }
    if (name.is("seed")) { script_seed(atoi(text.c_str())); return PLAYER_DONE; }
    if (name.is("echo")) { script_print("%s\n", text.c_str()); return PLAYER_DONE; }
    if (name.is("state")) { print_state(); return PLAYER_DONE; }
    if (name.is("until")) {
        double patience = DEFAULT_PATIENCE_MS;
        if (list.size() > 2 && list[list.size() - 2].is("within")) { patience = atof(list.back().c_str()) * 1000; list.cut(list.size() - 2); }
        if (holds(list)) return PLAYER_DONE;
        /* damaged engines make a journey slow: its time is added */
        if (g_ast_stat && g_ast_stat->moving && !player_lost()) stage = most(stage, least((int)g_ast_stat->journey_total, LONGEST_JOURNEY));
        return milliseconds() - started > patience + stage * 1000.0 ? fail("waited too long") : PLAYER_BUSY;
    }
    if (name.is("expect")) return holds(list) ? PLAYER_DONE : fail("it is not so");
    if (name.is("settle")) return waits() ? PLAYER_DONE : PLAYER_BUSY;
    if (name.is("look") || name.is("walk") || name.is("talk") || name.is("use") || name.is("get")) return act(name, list);
    if (name.is("phaser")) return set_phaser(atoi(text.c_str()));
    if (name.is("who")) {
        if (!is_mode("away") || !waits()) return PLAYER_BUSY;
        if (g_away_person == atoi(text.c_str())) return PLAYER_DONE;
        if (stage++ > 8) return fail("this member is not in the team");
        press_key("Space");
        return PLAYER_BUSY;
    }
    if (name.is("bridge")) {
        int arrow = text.find(" => ");
        return arrow < 0 ? bridge_place(text) : bridge_until(text.part(0, arrow), words(text.from(arrow + 4)));
    }
    if (name.is("save")) return admin(true, atoi(text.c_str()));
    if (name.is("load")) return admin(false, atoi(text.c_str()));
    if (name.is("engage")) return engage();
    if (name.is("warp")) return set_warp(atof(text.c_str()));
    if (name.is("course")) return choose_point(text);
    if (name.is("target")) return target(text);
    if (name.is("attack")) return attack(text);
    if (name.is("leave_battle")) return leave_battle();
    return PLAYER_UNKNOWN;
}

/** The story opens the star map to set a course, and leaves it by itself.  Not with damaged engines: Engage then only lowers the warp to what
 *  they give, and has to be pressed again.  Without any engine the map is closed. */
static bool resume_course(void) {
    enum { MAP_MS = 40000, MAP_AGAIN_MS = 10000, MAP_TRIES = 6 };
    static unsigned since;
    static int presses;
    if (map_command || g_vmstate->screen != SCREEN_ASTRO || !(is_mode("astro") || is_mode("busy"))) { since = 0; presses = 0; return false; }
    if (!since) since = milliseconds();
    if (milliseconds() - since < MAP_MS) return false;
    since = milliseconds() - MAP_MS + MAP_AGAIN_MS;
    NewwinsWindow *leave = window_for((const void *)astro_result_space), *button = window_for((const void *)astro_engage_pressed);
    if (!button) button = window_for((const void *)astro_open_course_panel);
    engines_out = !g_ast_stat->moving && g_player_systems && damage_propulsion_rating(0) == 0;
    if (g_ast_stat->moving || engines_out || ++presses > MAP_TRIES) button = leave;
    if (!button) return false;
    script_print("-- the star map stays open: %s\n", engines_out ? "the engines are out, close it" : button == leave ? "close it" : "engage");
    click(button);
    return true;
}
/** The time of a battle does not count for the command that waits: one can begin at any moment.  A battle has its own limit. */
static void leave_out_battle(void) {
    static unsigned last, fought;
    unsigned now = milliseconds(), passed = now - last;
    last = now;
    if (!g_combat_state || (!is_mode("tactical") && !is_mode("engineering"))) { fought = 0; return; }
    fought += passed;
    if (fought < BATTLE_PATIENCE_MS) started = now - started < passed ? now : started + passed;
}
bool player_busy(void) {
    if (automatic) g_speech_text_enabled = 1;       /* a new sttng.ini has Dialogs=OFF: no box to read, or to close */
    if (g_vmstate) leave_out_battle();
    script_flush();
    if (moving()) return true;
    if (automatic && g_vmstate && !g_admin_sprite) end_battle();
    return automatic && g_vmstate && !g_admin_sprite && (converse() || resume_flight() || resume_course());
}
void player_begin(void) { tries = 0; stage = 0; started = milliseconds(); problem.clear(); }
PlayerResult player_command(const Text &name, const Text &text) {
    unknown_condition.clear();
    map_command = name.is("bridge") || name.is("course") || name.is("warp") || name.is("engage") || (name.is("until") && contains(text, "mode astro"));
    PlayerResult result = run(name, text);
    if (!unknown_condition.empty()) return fail("there is no condition ", unknown_condition.c_str());
    if (result == PLAYER_BUSY && milliseconds() - started > (name.is("leave_battle") || name.is("attack") ? BATTLE_PATIENCE_MS : DEFAULT_PATIENCE_MS) && !name.is("until") && text.find("=> mode") < 0) result = fail("it takes too long");
    return result;
}
bool player_in_battle(void) { return g_vmstate && is_mode("tactical"); }
void player_abandon_battle(void) {
    g_space_mode = SCREEN_BRIDGE;
    g_reactor_warning_active = 1;       /* ends the battle's loop, as the Bridge button does */
}
static int kept_place(int slot) { return slot < 0 || slot >= SAVE_SLOTS ? 0 : slot; }
void player_keep_wishes(int slot) { kept_wishes[kept_place(slot)] = wishes; kept_refusals[kept_place(slot)] = refusals; }
void player_restore_wishes(int slot) { wishes = kept_wishes[kept_place(slot)]; refusals = kept_refusals[kept_place(slot)]; spoken.clear(); }
bool player_lost(void) { return g_vmstate && g_vmstate->screen == SCREEN_ENDING && is_mode("admin"); }
const char *player_problem(void) { return problem.c_str(); }
void player_print_state(void) { if (g_vmstate) print_state(); }
