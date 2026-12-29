/** @file view.h
 *  @brief What is on the game's screen: its windows, choices, things and ships.  The player of scripts (player.cpp) acts on it, and the recorder
 *  (recorder.cpp) reads from it what a click means.  Nothing here changes the game. */
#ifndef TREK_SCRIPT_VIEW_H
#define TREK_SCRIPT_VIEW_H

#include "types.h"
#include "text.h"
#include "newwins.h"
#include "object.h"
#include "panel.h"
#include "classes.h"
#include "globals.h"
#include "combat.h"

/** The last row of the picture on an away mission; the controls are under it. */
enum { ROOM_LAST_LINE = 399 };
/** The numbers of the crew are below it. */
enum { CREW = 9 };

typedef List<NewwinsWindow *> Windows;

/* ---- texts; there is no difference between large and small letters ---- */
bool same(const Text &text, const Text &other);
bool contains(const Text &text, const Text &part);

/* ---- windows ---- */
Windows reachable(void);
WinHandler *handler_of(NewwinsWindow *window, int event, const void *callback);
NewwinsWindow *window_for(const void *callback, int event = WIN_PRESS);

struct Choice {
    NewwinsWindow *window;
    Text text;
    ScrollTextWindow *list;
    int number;
    Choice() { window = 0; list = 0; number = 0; }
    Choice(NewwinsWindow *window_, const char *text_, ScrollTextWindow *list_, int number_) : text(text_) { window = window_; list = list_; number = number_; }
};
List<Choice> choices(void);
/** The box with what somebody says, or 0. */
TalkWindow *talk_box(void);
/** What it says, in one line. */
Text words_of(const TalkWindow *talk);

/* ---- where the game is ---- */
const char *mode(void);
bool is_mode(const char *name);
bool crew_walks(void);
bool waits(void);

/* ---- things and ships ---- */
bool in_list(ListNode *list, int id);
/** The place of something in the inventory, or -1. */
int item_place(int id);
CombatShip *ship_called(const Text &name);
int other_ships(void);

#endif
