/** @file player.cpp
 *  @brief The commands of a script that play the game (player.h).
 *
 *  The player looks at the game's windows, objects and crew to know what is on the screen, and acts as a player does: with the mouse and the
 *  keyboard.  It changes nothing in the game itself.  This file is compiled as the game's own files are (enums of one byte), so it must not
 *  use SDL's structures. */
#if defined(PLATFORM_SDL)
#include "script.h"
#include "player.h"
#include "away.h"
#include "awayteam.h"
#include "bridge.h"
#include "astro.h"
#include "codes.h"
#include "hail.h"
#include "lists.h"
#include "newwins.h"
#include "object.h"
#include "object_codes.h"
#include "panel.h"
#include "classes.h"
#include "space_env.h"

uint64_t clock_ns(void);

extern NewwinsWindow g_main_window;
extern Sprite *g_admin_sprite;
extern NewwinsWindow *g_admin_panel;
extern int g_ui_mode, g_course_pending, g_space_page;
extern ListNode *g_delayed_actions;
extern int astro_engage_pressed(NewwinsButton *button, int item, int event);
extern int transprm_energize_bar_mouse(NewwinsWindow *window, WinHandler *control, WinInput *event);
extern int adminmnu_select_slot_save(void), adminmnu_select_game_load(void);

namespace {

enum { ROOM_LAST_LINE = 399, SETTLED_MS = 400, TALK_MS = 250, CHOICE_MS = 200, SLOTS = 6, SLOT_LINE = 21, SLOT_TOP = 0x12, DOOR_MS = 2500, ACTION_MS = 1500, KEY_MS = 400, MODE_MS = 15000, STALE_MS = 6000, AIM_MS = 9000, AIM_TRIES = 8, OTHER_AFTER = 2, AIM_LAST_MS = 90000 };
const int GET_TRIES = 3;
const int CREW = 9;             /* ids below it are the away team's */
/** Whom `talk` addresses, and whether anyone but the team's own idle chatter spoke since. */
int asked = -1;
bool answered;
enum { DEFAULT_PATIENCE_MS = 180000, SLIDER_X = 0x1a0, SLIDER_STEP = 13, SLIDER_ROW_CENTRE = 0x19a, LAST_CREW = 0x10 };

typedef std::vector<NewwinsWindow *> Windows;

uint64_t milliseconds(void) { return clock_ns() / 1000000; }
int centre_x(const WindowRect &r) { return (r.left + r.right) / 2; }
int centre_y(const WindowRect &r) { return (r.top + r.bottom) / 2; }

std::string lower(std::string text) {
    for (size_t i = 0; i < text.size(); i++) text[i] = (char)tolower((unsigned char)text[i]);
    return text;
}
bool contains(const std::string &text, const std::string &part) { return lower(text).find(lower(part)) != std::string::npos; }

/* ---- the windows ---- */

/** The windows that a click can reach, in the order in which newwins_dispatch offers it to them. */
void collect(NewwinsWindow *window, Windows &found) {
    for (; window; window = window->next) {
        if (!(window->flags & WIN_DISABLED)) {
            found.push_back(window);
            collect(window->child, found);
            if (window->flags & WIN_MODAL) return;
        }
    }
}
Windows reachable(void) {
    Windows found;
    collect(g_main_window.child, found);
    return found;
}
WinHandler *handler_of(NewwinsWindow *window, int event, const void *callback) {
    for (int i = 0; i < window->handler_count; i++)
        if (window->handlers[i].event == event && window->handlers[i].callback == callback) return &window->handlers[i];
    return 0;
}
/** The first window whose click goes to `callback`, or a button that calls it. */
NewwinsWindow *window_for(const void *callback, int event = WIN_PRESS) {
    Windows windows = reachable();
    for (size_t i = 0; i < windows.size(); i++) {
        if (handler_of(windows[i], event, callback)) return windows[i];
        WinHandler *button = handler_of(windows[i], WIN_PRESS, (const void *)newwins_button_press);
        if (button && button->arg == (intptr)callback) return windows[i];
    }
    return 0;
}

struct Choice { NewwinsWindow *window; std::string text; ScrollTextWindow *list; int number; };

/** What the player can choose now: rows of a menu, buttons of a question, paragraphs of a list. */
std::vector<Choice> choices(void) {
    std::vector<Choice> found;
    Windows windows = reachable();
    for (size_t i = 0; i < windows.size(); i++) {
        WinHandler *press = handler_of(windows[i], WIN_PRESS, (const void *)newwins_return_arg);
        if (!press) {
            if (!handler_of(windows[i], WIN_DRAW, (const void *)newwins_scroll_draw)) continue;
            ScrollTextWindow *list = (ScrollTextWindow *)windows[i]->parent;
            for (int number = 0; number < list->count; number++) {
                Choice choice = {0, "", list, number};
                for (char **line = list->paragraphs[number]; *line; line++) { if (!choice.text.empty()) choice.text += " "; choice.text += *line; }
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
        if (label) { Choice choice = {windows[i], (const char *)label->arg, 0, (int)found.size()}; found.push_back(choice); }
    }
    return found;
}
TalkWindow *talk_box(void) {
    Windows windows = reachable();
    for (size_t i = 0; i < windows.size(); i++)
        if (WinHandler *press = handler_of(windows[i], WIN_PRESS, (const void *)newwins_dialog_event)) return (TalkWindow *)press->arg;
    return 0;
}

/* ---- where the game is ---- */

const char *mode(void) {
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
bool is_mode(const char *name) { return strcmp(mode(), name) == 0; }

bool crew_walks(void) {
    for (ListNode *node = g_vmstate->awayTeam; node; node = node->next) {
        Object *member = (Object *)node->data;
        if (member->screen == g_vmstate->screen && member->sprite && member->id == g_away_person && member->sprite->has_path()) return true;
    }
    return false;
}
/** The game waits for the player. */
bool waits(void) {
    static uint64_t since, stands;
    bool quiet = false;
    if (is_mode("away")) {
        /* an action that waits for a walk stays behind when talk ends the walk; a player clicks again */
        if (crew_walks() || !g_delayed_actions || !stands) stands = milliseconds();
        quiet = !crew_walks() && !object_queue_nonempty() && (!g_delayed_actions || milliseconds() - stands > STALE_MS);
    }
    else if (is_mode("bridge")) quiet = g_pending_hail.type == -1 && g_pending_hail.conversation == -1 && !g_course_pending;
    else if (is_mode("transporter") || is_mode("astro") || is_mode("tactical")) quiet = true;
    uint64_t now = milliseconds();
    if (!quiet) { since = 0; return false; }
    if (!since) since = now;
    return now - since >= SETTLED_MS;
}

/* ---- the mouse ---- */

/** A click, drag or key of several steps: one step a frame or more. */
struct Move { int what; int x, y; std::string key; int frames; };
enum { MOVE_TO, BUTTON_DOWN, BUTTON_UP, KEY_DOWN, KEY_UP, PAUSE };
std::vector<Move> moves;
size_t move_at;
int frames_left;

void add(int what, int x, int y, const char *key = "", int frames = 4) { Move move = {what, x, y, key, frames}; moves.push_back(move); }
void click(int x, int y) { add(MOVE_TO, x, y); add(BUTTON_DOWN, x, y); add(BUTTON_UP, x, y); }
void click(NewwinsWindow *window) { click(centre_x(window->rect), centre_y(window->rect)); }
void drag(int x, int y, int to_x, int to_y) {
    add(MOVE_TO, x, y);
    add(BUTTON_DOWN, x, y);
    for (int step = 1; step <= 4; step++) add(MOVE_TO, x + (to_x - x) * step / 4, y + (to_y - y) * step / 4);
    add(BUTTON_UP, to_x, to_y);
}
void pause(int ms) { add(PAUSE, 0, 0, "", ms * 60 / 1000); }
void press_key(const char *key) { add(KEY_DOWN, 0, 0, key); add(KEY_UP, 0, 0, key); }

/** Makes the moves that wait; false when there are none left. */
bool moving(void) {
    if (frames_left > 0) { frames_left--; return true; }
    if (move_at == moves.size()) { moves.clear(); move_at = 0; return false; }
    Move move = moves[move_at++];
    switch (move.what) {
    case MOVE_TO: script_mouse(move.x, move.y); break;
    case BUTTON_DOWN: script_button(true, move.x, move.y); break;
    case BUTTON_UP: script_button(false, move.x, move.y); break;
    case KEY_DOWN: script_key(move.key.c_str(), true); break;
    case KEY_UP: script_key(move.key.c_str(), false); break;
    }
    frames_left = move.frames;
    return true;
}

/* ---- the answers ---- */

struct Wish { std::string text; bool once; };
std::vector<Wish> wishes, refusals;
std::vector<std::string> chosen;
bool automatic, verbose;
uint64_t dialog_since;
const void *last_dialog;
std::string last_said;

int times_chosen(const std::string &text) {
    int count = 0;
    for (size_t i = 0; i < chosen.size(); i++) count += chosen[i] == text;
    return count;
}
bool refused(const std::string &text) {
    for (size_t i = 0; i < refusals.size(); i++) if (contains(text, refusals[i].text)) return true;
    return false;
}
/** The wish that was made last, else the choice that was made least often, the first of these. */
int choose(const std::vector<Choice> &list) {
    for (size_t wish = wishes.size(); wish-- > 0;)
        for (size_t i = 0; i < list.size(); i++)
            if (contains(list[i].text, wishes[wish].text)) {
                if (wishes[wish].once) wishes.erase(wishes.begin() + wish);
                return (int)i;
            }
    int best = -1;
    for (size_t i = 0; i < list.size(); i++)
        if (!refused(list[i].text) && (best < 0 || times_chosen(list[i].text) < times_chosen(list[best].text))) best = (int)i;
    return best < 0 ? 0 : best;
}

void show(NewwinsWindow *backdrop_free, const Choice &choice) {
    (void)backdrop_free;
    if (choice.window) { click(choice.window); return; }
    /* the paragraph is not on the screen: scroll to it, and look again */
    click(choice.list->first_paragraph > choice.number ? (NewwinsWindow *)choice.list->up_button : (NewwinsWindow *)choice.list->down_button);
}

/** Closes talk boxes and answers questions.  Returns true while there is one. */
bool converse(void) {
    static int waiting_choice = -1;
    std::vector<Choice> list = choices();
    TalkWindow *talk = list.empty() ? talk_box() : 0;
    const void *dialog = talk ? (const void *)talk : list.empty() ? 0 : (const void *)(list[0].list ? (void *)list[0].list : (void *)list[0].window);
    std::string said;
    if (talk) for (char **line = talk->lines; line && *line; line++) { if (!said.empty()) said += " "; said += *line; }
    for (size_t i = 0; i < list.size(); i++) said += "|" + list[i].text;
    uint64_t now = milliseconds();
    if (dialog != last_dialog || said != last_said) {
        last_dialog = dialog;
        last_said = said;
        dialog_since = now;
        waiting_choice = -1;
        if (talk) {
            Object *speaker = talk->speaker >= 0 ? object_find_loaded(talk->speaker) : 0;
            printf("  %s: %s\n", speaker ? speaker->name : "-", said.c_str());
            if (speaker && (speaker->id >= CREW || speaker->id == asked)) answered = true;
        }
    }
    if (!dialog) return false;
    if (talk) {
        if (now - dialog_since < TALK_MS) return true;
        dialog_since = now;
        click(centre_x(talk->rect), centre_y(talk->rect));
        return true;
    }
    if (now - dialog_since < CHOICE_MS) return true;
    if (waiting_choice < 0) {
        waiting_choice = choose(list);
        answered = true;
        for (size_t i = 0; i < list.size(); i++) printf("  %c %s\n", (int)i == waiting_choice ? '>' : ' ', list[i].text.c_str());
        chosen.push_back(list[waiting_choice].text);
    }
    dialog_since = now;
    show(0, list[waiting_choice]);
    return true;
}

/* ---- objects ---- */

Object *named(ListNode *list, const std::string &name) {
    for (; list; list = list->next) if (lower(((Object *)list->data)->name) == lower(name)) return (Object *)list->data;
    for (; list; list = list->next) if (contains(((Object *)list->data)->name, name)) return (Object *)list->data;
    return 0;
}
/** An object by its number in hex, or by the name of one that is here. */
Object *object_called(const std::string &name) {
    char *end;
    long id = strtol(name.c_str(), &end, 16);
    if (*end == 0 && !name.empty() && name.size() >= 5) return object_find_loaded(id);
    ListNode *lists[] = {g_vmstate->lists[L_ON_SCREEN], g_vmstate->awayTeam, g_vmstate->stunnedCrew, g_vmstate->lists[L_STUNNED], g_vmstate->lists[L_INVENTORY]};
    for (size_t i = 0; i < sizeof lists / sizeof *lists; i++) if (Object *object = named(lists[i], name)) return object;
    return 0;
}
int item_place(int id) {
    for (int i = 0; i < g_away_items_used; i++) if (g_away_items[i].id == id) return i;
    return -1;
}

/** A point of the room where a click finds the object, nearest to its middle. */
bool point_of(Object *object, int *x, int *y) {
    int left, top, right, bottom, best = -1;
    if (!object->sprite) return false;
    if (object->universe.x != -1 && object->universe.y != -1) {
        left = object->universe.x; top = object->universe.y;
        right = left + object->width - 1; bottom = top + object->height - 1;
    } else {
        left = object->sprite->rect.left; top = object->sprite->rect.top;
        right = object->sprite->rect.right; bottom = object->sprite->rect.bottom;
    }
    int middle_x = (left + right) / 2, middle_y = (top + bottom) / 2, step = std::max(1, std::min(right - left, bottom - top) / 24);
    for (int py = std::max(top, 0); py <= std::min(bottom, (int)ROOM_LAST_LINE); py += step)
        for (int px = std::max(left, 0); px <= std::min(right, 639); px += step) {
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

std::vector<std::string> words(const std::string &text) {
    std::vector<std::string> found;
    std::string word;
    bool quoted = false;
    for (size_t i = 0; i <= text.size(); i++) {
        char c = i < text.size() ? text[i] : ' ';
        if (c == '"') { quoted = !quoted; continue; }
        if (isspace((unsigned char)c) && !quoted) { if (!word.empty()) found.push_back(word); word.clear(); }
        else word += c;
    }
    return found;
}
std::string word(const std::vector<std::string> &list, size_t i) { return i < list.size() ? list[i] : std::string(); }
int hex(const std::string &text) { return (int)strtol(text.c_str(), 0, 16); }

bool in_list(ListNode *list, int id) {
    for (; list; list = list->next) if (((Object *)list->data)->id == id) return true;
    return false;
}
/** `mode NAME`, `world WW [SS]`, `state ID N`, `active ID`, `gone ID`, `have ID`, `here ID`, `crew ID`, `quiet`, `beam WW` (a place to beam down to), each after `not` for its opposite. */
bool holds(std::vector<std::string> test) {
    if (word(test, 0) == "not") { test.erase(test.begin()); return !holds(test); }
    std::string what = word(test, 0);
    int id = hex(word(test, 1));
    Object *object = 0;
    if (what == "mode") return is_mode(word(test, 1).c_str());
    if (what == "world") return g_vmstate->world == id && (test.size() < 3 || g_vmstate->screen == hex(word(test, 2)));
    if (what == "quiet") return waits();
    if (what == "beam") return g_vmstate->beamWorld == id;
    if (what == "have") return item_place(id) >= 0;
    if (what == "crew") return in_list(g_vmstate->awayTeam, id);
    if (what == "here") return in_list(g_vmstate->lists[L_ON_SCREEN], id);
    object = object_find(id);
    if (what == "state") return object && object->state == atoi(word(test, 2).c_str());
    if (what == "active") return object && (object->flags.packed & OBJ_ACTIVE);
    if (what == "gone") return !object || !(object->flags.packed & OBJ_ACTIVE);
    fprintf(stderr, "script: unknown condition %s\n", what.c_str());
    return true;
}

void print_object(Object *object, const char *list) {
    int x = -1, y = -1;
    bool seen = object->sprite && point_of(object, &x, &y);
    printf("  %-5s %06x %-20s state %d flags %04x walk %d exit %d at %d,%d%s\n", list, object->id, object->name, object->state,
           (unsigned)object->flags.packed & 0xffff, object->walkType, object->exitFlags, seen ? x : object->x, seen ? y : object->y, seen ? "" : object->sprite ? " (hidden)" : " (no picture)");
}
void print_state(void) {
    printf("[%.1f s] mode %s world %x screen %x person %d phaser %d page %d items from %d verb %d holding %x\n", milliseconds() / 1000.0, mode(), g_vmstate->world, g_vmstate->screen,
           g_away_person, g_vmstate->phaserSetting, g_space_page,
           g_away_first_item, g_away_verb, g_away_selected_item ? g_away_selected_item->id : 0);
    if (g_vmstate->world == WORLD_ENTERPRISE || !g_away_screen_window) return;
    if (crew_walks() || object_queue_nonempty() || g_delayed_actions)
        printf("  waits for:%s%s%s\n", crew_walks() ? " a walk" : "", object_queue_nonempty() ? " the queue" : "", g_delayed_actions ? " delayed actions" : "");
    for (ListNode *node = g_vmstate->awayTeam; node; node = node->next) {
        Object *member = (Object *)node->data;
        printf("  crew  %d %s health %d at %d,%d screen %x\n", member->id, member->name, member->phaser ? member->phaser->health : -1, member->x, member->y, member->screen);
    }
    for (ListNode *node = g_vmstate->stunnedCrew; node; node = node->next) print_object((Object *)node->data, "down");
    for (int i = 0; i < g_away_items_used; i++) {
        Object *item = object_find(g_away_items[i].id);
        printf("  item  %06x %s\n", g_away_items[i].id, item ? item->name : "?");
    }
    for (ListNode *node = g_vmstate->lists[L_ON_SCREEN]; node; node = node->next) print_object((Object *)node->data, "here");
}

/** One command may take several turns; `stage` counts them. */
int stage;
uint64_t started;
int tries;
std::string problem;

PlayerResult fail(const std::string &why) { problem = why; return PLAYER_FAILED; }

void choose_verb(const char *key) { if (window_for((const void *)awayteam_key, WIN_KEY)) press_key(key); }

/** Brings an item of the inventory into view; true when it is. */
bool show_item(int place) {
    if (place < g_away_first_item) { click(g_away_scroll_up); pause(KEY_MS); return false; }
    if (place >= g_away_first_item + SLOTS) { click(g_away_scroll_down); pause(KEY_MS); return false; }
    return true;
}

/** look, walk, talk, use, get: VERB OBJECT; use ITEM on OBJECT. With `=> CONDITION` at the end it is repeated until that holds. */
PlayerResult act(const std::string &verb, std::vector<std::string> list) {
    std::vector<std::string> aim;
    for (size_t i = 0; i < list.size(); i++) if (list[i] == "=>") { aim.assign(list.begin() + i + 1, list.end()); list.resize(i); }
    if (!aim.empty() && holds(aim)) return PLAYER_DONE;
    if (stage == 4 && is_mode("bridge")) return PLAYER_DONE;        /* the team was beamed up */
    if (!is_mode("away")) return PLAYER_BUSY;
    std::string item_name, name = word(list, 0);
    for (size_t i = 1; i + 1 < list.size(); i++) if (list[i] == "on") { item_name = word(list, 0); name = list[i + 1]; }
    if (stage == 0) {
        if (!waits()) return PLAYER_BUSY;
        int wanted = verb == "look" ? VERB_LOOK : verb == "walk" ? VERB_WALK : verb == "talk" ? VERB_TALK : VERB_USE;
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
        if (place < 0) return fail("the team does not have " + item_name);
        if (!show_item(place)) return PLAYER_BUSY;
        if (g_away_selected_item && g_away_selected_item->id == item->id) { stage = 2; return PLAYER_BUSY; }
        click(g_away_item_windows[place - g_away_first_item]);
        pause(KEY_MS);
        return PLAYER_BUSY;
    }
    if (stage == 2) {
        int x, y;
        if (verb == "walk" && isdigit((unsigned char)name[0]) && list.size() == 2 && name.size() < 4) {
            click(atoi(name.c_str()), atoi(list[1].c_str()));
            stage = 3;
            return PLAYER_BUSY;
        }
        if (Object *object = object_called(name)) {
            if (verb != "get" && item_place(object->id) >= 0) {       /* something in the inventory */
                if (!show_item(item_place(object->id))) return PLAYER_BUSY;
                click(g_away_item_windows[item_place(object->id) - g_away_first_item]);
                stage = 3;
                return PLAYER_BUSY;
            }
            if (point_of(object, &x, &y)) {
                if (verb == "get") drag(x, y, centre_x(g_away_item_windows[2]->rect), centre_y(g_away_item_windows[2]->rect));
                else click(x, y);
                asked = object->id;
                answered = false;
                stage = 3;
                return PLAYER_BUSY;
            }
        }
        /* it may still have to appear, or someone stands before it */
        if (milliseconds() - started > 20000) return fail(name + " cannot be clicked");
        return PLAYER_BUSY;
    }
    static uint64_t acted;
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
    if (verb == "talk" && !answered && tries++ < GET_TRIES) { stage = 0; return PLAYER_BUSY; }
    if (verb == "get" && tries++ < GET_TRIES) {                      /* the game forgets it when someone starts to talk */
        Object *object = object_called(name);
        if (object && item_place(object->id) < 0 && in_list(g_vmstate->lists[L_ON_SCREEN], object->id)) { stage = 0; return PLAYER_BUSY; }
    }
    return PLAYER_DONE;
}

PlayerResult set_phaser(int row) {
    if (!is_mode("away")) return PLAYER_BUSY;
    if (stage++ == 0) { click(SLIDER_X + row * SLIDER_STEP, SLIDER_ROW_CENTRE); return PLAYER_BUSY; }
    return PLAYER_DONE;
}

/** A place of the bridge by its label. */
PlayerResult bridge_place(const std::string &label) {
    struct Hotspot { char *label; };
    if (!is_mode("bridge")) return stage ? PLAYER_DONE : PLAYER_BUSY;
    if (stage == 0) {
        if (!waits()) return PLAYER_BUSY;
        Windows windows = reachable();
        for (size_t i = 0; i < windows.size(); i++)
            if (WinHandler *press = handler_of(windows[i], WIN_PRESS, (const void *)bridge_room_empty))
                if (contains(((Hotspot *)press->arg)->label, label)) { click(windows[i]); stage = 1; return PLAYER_BUSY; }
        /* the viewscreen covers the bridge */
        NewwinsWindow *view = window_for((const void *)bridge_toggle_viewscreen);
        if (!view || milliseconds() - started > MODE_MS) return fail("no place on the bridge is called " + label);
        click(view);
        pause(DOOR_MS);
        return PLAYER_BUSY;
    }
    return milliseconds() - started > DOOR_MS && waits() ? PLAYER_DONE : PLAYER_BUSY;
}

/** `save N`, `load N`: the admin menu, slot 1 to 9. */
PlayerResult admin(bool saving, int slot) {
    static double pressed_at;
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
        click(button);
        stage = 2;
        return PLAYER_BUSY;
    }
    if (stage == 2) {
        click(centre_x(g_admin_panel->rect), g_admin_panel->rect.top + SLOT_TOP + (slot - 1) * SLOT_LINE + SLOT_LINE / 2);
        if (saving) press_key("Return");
        stage = 3;
        pressed_at = milliseconds();
    } else if (milliseconds() - pressed_at > DOOR_MS) {        /* a click came before the menu was ready */
        stage = 1;
    }
    return PLAYER_BUSY;
}

PlayerResult engage(void) {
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

/** Leaves the battle's screen by its Bridge button. */
PlayerResult leave_battle(void) {
    if (!is_mode("tactical")) return PLAYER_DONE;
    if (stage++ == 0 && g_space_env) {
        PanelItem &item = g_space_env->panels[g_space_page].items[0];
        click((item.left + item.right) / 2, (item.top + item.bottom) / 2);
    }
    if (stage > 120) stage = 0;
    return PLAYER_BUSY;
}

PlayerResult run(const std::string &name, const std::string &text) {
    std::vector<std::string> list = words(text);
    if (name == "play") { automatic = word(list, 0) != "off"; return PLAYER_DONE; }
    if (name == "say" || name == "prefer") { Wish wish = {text, name == "say"}; wishes.push_back(wish); return PLAYER_DONE; }
    if (name == "refuse") { Wish wish = {text, false}; refusals.push_back(wish); return PLAYER_DONE; }
    if (name == "forget") { wishes.clear(); refusals.clear(); chosen.clear(); return PLAYER_DONE; }
    if (name == "seed") { crt_srand((unsigned)atoi(text.c_str())); return PLAYER_DONE; }
    if (name == "echo") { printf("%s\n", text.c_str()); return PLAYER_DONE; }
    if (name == "state") { print_state(); return PLAYER_DONE; }
    if (name == "until") {
        double patience = DEFAULT_PATIENCE_MS;
        if (list.size() > 2 && list[list.size() - 2] == "within") { patience = atof(list.back().c_str()) * 1000; list.resize(list.size() - 2); }
        if (holds(list)) return PLAYER_DONE;
        return milliseconds() - started > patience ? fail("waited too long") : PLAYER_BUSY;
    }
    if (name == "expect") return holds(list) ? PLAYER_DONE : fail("it is not so");
    if (name == "settle") return waits() ? PLAYER_DONE : PLAYER_BUSY;
    if (name == "look" || name == "walk" || name == "talk" || name == "use" || name == "get") return act(name, list);
    if (name == "phaser") return set_phaser(atoi(text.c_str()));
    if (name == "who") {
        if (!is_mode("away") || !waits()) return PLAYER_BUSY;
        if (g_away_person == atoi(text.c_str())) return PLAYER_DONE;
        if (stage++ > 8) return fail("this member is not in the team");
        press_key("Space");
        return PLAYER_BUSY;
    }
    if (name == "bridge") return bridge_place(text);
    if (name == "save") return admin(true, atoi(text.c_str()));
    if (name == "load") return admin(false, atoi(text.c_str()));
    if (name == "engage") return engage();
    if (name == "leave_battle") return leave_battle();
    return PLAYER_UNKNOWN;
}

}  // namespace

bool player_busy(void) {
    fflush(stdout);
    if (moving()) return true;
    return automatic && g_vmstate && !g_admin_sprite && converse();
}
void player_begin(void) { tries = 0; stage = 0; started = milliseconds(); problem.clear(); }
PlayerResult player_command(const std::string &name, const std::string &text) {
    PlayerResult result = run(name, text);
    if (result == PLAYER_BUSY && milliseconds() - started > DEFAULT_PATIENCE_MS && name != "until") result = fail("it takes too long");
    return result;
}
const char *player_problem(void) { return problem.c_str(); }
void player_print_state(void) { if (g_vmstate) print_state(); }
#endif
