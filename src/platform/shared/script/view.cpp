/** @file view.cpp
 *  @brief What is on the game's screen (view.h).  Compiled as the game's own files are, like player.cpp.
 *  @cflags -5s -ot -s */
#include <ctype.h>
#include "types.h"
#include "text.h"
#include "script.h"
#include "view.h"
#include "away.h"
#include "awayteam.h"
#include "bridge.h"
#include "astro.h"
#include "codes.h"
#include "hail.h"
#include "lists.h"
#include "object_codes.h"
#include "globals.h"
#include "damage.h"
#include "units.h"
#include "space.h"
#include "geoload.h"
#include "cpputils.h"

extern NewwinsWindow g_main_window;
extern Sprite *g_admin_sprite;
extern int g_ui_mode, g_course_pending;
extern ListNode *g_delayed_actions;
extern int astro_engage_pressed(NewwinsButton *button, int item, int event);
extern int transprm_energize_bar_mouse(NewwinsWindow *window, WinHandler *control, WinInput *event);

enum { SETTLED_MS = 400, STALE_MS = 6000 };


/** Compares without a difference between large and small letters. */
static bool same_letters(const char *text, const char *part, int count) {
    for (int i = 0; i < count; i++) if (tolower((unsigned char)text[i]) != tolower((unsigned char)part[i])) return 0;
    return 1;
}
bool same(const Text &text, const Text &other) { return text.size() == other.size() && same_letters(text.c_str(), other.c_str(), text.size()); }
bool contains(const Text &text, const Text &part) {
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
NewwinsWindow *window_for(const void *callback, int event) {
    Windows windows = reachable();
    for (int i = 0; i < windows.size(); i++) {
        if (handler_of(windows[i], event, callback)) return windows[i];
        WinHandler *button = handler_of(windows[i], WIN_PRESS, (const void *)newwins_button_press);
        if (button && button->arg == (intptr)callback) return windows[i];
    }
    return 0;
}

/** What the player can choose now: rows of a menu, buttons of a question, paragraphs of a list. */
List<Choice> choices(void) {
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
TalkWindow *talk_box(void) {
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
/** The kinds of a pending hail without words that bridge_dispatch_pending takes.  Any other stays for good and means nothing there. */
bool bridge_acts_on(int hail_type) {
    return hail_type == HAIL_TO_TACTICAL || hail_type == HAIL_NEXT_BATTLE || hail_type == HAIL_SHIPS_WARP_OUT || hail_type == HAIL_SET_TRIGGER;
}
/** The game waits for the player. */
bool waits(void) {
    static unsigned since, stands;
    bool quiet = false;
    if (is_mode("away")) {
        /* an action that waits for a walk stays behind when talk ends the walk; a player clicks again */
        if (crew_walks() || !g_delayed_actions || !stands) stands = script_milliseconds();
        quiet = !crew_walks() && !object_queue_nonempty() && (!g_delayed_actions || script_milliseconds() - stands > STALE_MS);
    }
    else if (is_mode("bridge")) quiet = g_pending_hail.conversation == -1 && !bridge_acts_on(g_pending_hail.type) && !g_course_pending;
    else if (is_mode("transporter") || is_mode("astro") || is_mode("tactical")) quiet = true;
    unsigned now = script_milliseconds();
    if (!quiet) { since = 0; return false; }
    if (!since) since = now;
    return now - since >= SETTLED_MS;
}

/** The other ship in the battle whose name contains this. */
CombatShip *ship_called(const Text &name) {
    for (int i = 0; is_mode("tactical") && g_combat_state && i < 8; i++) {
        CombatShip *ship = g_combat_state->ships[i];
        if (ship && ship != g_combat_state->player && !ship->destroyed && contains(ship->name, name)) return ship;
    }
    return 0;
}

bool in_list(ListNode *list, int id) {
    for (; list; list = list->next) if (((Object *)list->data)->id == id) return true;
    return false;
}
/** The other ships that can still fight. */
int other_ships(void) {
    int count = 0;
    for (int i = 0; g_combat_state && i < 8; i++) {
        CombatShip *ship = g_combat_state->ships[i];
        if (ship && ship != g_combat_state->player && ship->ship_class != SHIP_PROBE && !ship->destroyed && !(ship->flags & (SHIP_DISABLED | SHIP_BLOWN_UP))) count++;
    }
    return count;
}
int item_place(int id) {
    for (int i = 0; i < g_away_items_used; i++) if (g_away_items[i].id == id) return i;
    return -1;
}
Text words_of(const TalkWindow *talk) {
    Text words;
    if (talk) for (char **line = talk->lines; line && *line; line++) { if (!words.empty()) words.add(" "); words.add(*line); }
    return words;
}
