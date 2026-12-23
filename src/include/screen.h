/** @file screen.h
 *  @brief Functions of newobj/screen.cpp. */
#ifndef TREK_SCREEN_H
#define TREK_SCREEN_H
#include "types.h"

struct ListNode;
struct WorldScreen;

void load_screen(int screen, char reload);
bool load_world(int world, char reload);
WorldScreen *screen_build_object_list(int screen, ListNode *screens);
void screen_free_sprites(ListNode *list);
void screen_load_crew_and_inventory(void);
ListNode *screen_load_world_tables(int world);
void screen_place_away_team(ListNode *team, char keep, char place, int position);
void screen_unload_objects(WorldScreen *entry, int screen);

#endif
