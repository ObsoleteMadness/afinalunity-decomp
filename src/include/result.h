/** @file result.h
 *  @brief Functions of newobj/result.cpp. */
#ifndef TREK_RESULT_H
#define TREK_RESULT_H
#include "types.h"

class AlterR;
class BeamR;
class CTX;
class ChoiceR;
class CommR;
class CommandR;
class Cond;
class ConvR;
class GeneralR;
struct ListNode;
class PathR;
class PlanetR;
class ReactR;
struct Result;
class ScreenR;
struct ShipR;
class TriggerR;

int result_alter(CTX *ctx, AlterR *result);
int result_beamdown(CTX *ctx, BeamR *result);
unsigned result_check_condition(CTX *ctx, Cond *condition);
int result_choice(CTX *ctx, ChoiceR *result);
int result_command(CTX *ctx, CommandR *result);
int result_communicate(CTX *ctx, CommR *result);
int result_conversation(CTX *ctx, ConvR *result);
int result_encounter(CTX *ctx, Result *result);
void result_free_entry_list(ListNode *entries);
int result_game(CTX *ctx, Result *result);
int result_general(CTX *ctx, GeneralR *result);
int result_path(CTX *ctx, PathR *result);
int result_planet(CTX *ctx, PlanetR *result);
int result_reaction(CTX *ctx, ReactR *result);
unsigned result_run_entries(CTX *ctx, ListNode *entries);
int result_run_list(CTX *ctx, ListNode *results);
int result_screen(CTX *ctx, ScreenR *result);
int result_ship(CTX *ctx, ShipR *result);
int result_trigger(CTX *ctx, TriggerR *result);
char result_within_distance(int distance, int x1, int y1, int x2, int y2);

#endif
