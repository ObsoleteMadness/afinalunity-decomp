/** @file player.h
 *  @brief The commands of a script that play the game.  They act with the mouse and the keyboard and wait until the game is ready for them.
 *
 *    play [off]                 talk boxes are closed, questions answered and won battles left (or not) while the other commands wait
 *    say TEXT                   the next choice that contains TEXT is taken, once;  prefer TEXT: always;  refuse TEXT: only if nothing else is left
 *    forget                     drops these wishes.  Without one the choice that was taken least often is taken, so a conversation is talked through
 *    look|walk|talk|use|get OBJECT      an away mission; OBJECT is a number (030417) or a name; `walk X Y` a point of the room
 *    use ITEM on OBJECT         something of the inventory
 *    who N                      chooses the member of the team (0 Picard, 1 Riker, 2 Data, 3 Troi, 4 Worf, 5 Crusher, 6 La Forge)
 *    phaser N                   0 to 15: below 4 off, then low, medium, high
 *    beam [N ...] [ITEM ...]    in the transporter room: chooses these members of the team and these things, or takes what is proposed, and beams down
 *    drag X Y X Y               presses the button at the first point and lets go at the second
 *    difficulty LEVEL           easy, normal or hard
 *    bridge PLACE               clicks a place of the bridge ("Turbolift", "Comms", "Conf. Lounge", "Talk to Riker", ...);  => CONDITION: again until it holds
 *    engage                     the star map's Engage
 *    course X Y Z               chooses a point on the star map: 20 * sector + cell, so 3-1-3 / 9-14-16 is 69 34 76
 *    warp N                     sets the star map's speed
 *    target NAME                in a battle: chooses the ship whose name contains NAME, with the Tab key
 *    attack NAME                in a battle: chooses that ship and fires at it until it is destroyed or the battle has ended, or => CONDITION
 *    leave_battle               the tactical screen's Bridge button, as soon as the story allows it
 *    save N, load N             the admin menu, slot 1 to 9
 *    settle                     waits until the game waits for the player
 *    until CONDITION [within SECONDS]    waits;  expect CONDITION: fails at once
 *        [not] mode NAME (bridge, away, astro, transporter, tactical, engineering, choice, talk, admin, busy) | world WW [SS] | state ID N |
 *        active ID | gone ID | have ID | here ID | crew N | enemy NAME (such a ship is in the battle) | disabled NAME (it cannot fight any more, or is gone) | quiet | arrived (on the bridge, the ship has stopped) |
 *        won (the story is at its good end: the last film and the credits follow, then the program ends) |
 *        said "TEXT" (a line spoken since the last `said` that came true, or `forget`)
 *    state                      prints where the game is and what is in the room
 *    beamto WW SS               a shortcut for tests: the transporter's destination, as the story sets it (`bridge Turbolift` goes there)
 *    battle NN                  a shortcut for tests: from the bridge into the battle of screen NN of world 10
 *    seed N                     makes the game's random numbers repeatable
 *    echo TEXT */
#ifndef TREK_SCRIPT_PLAYER_H
#define TREK_SCRIPT_PLAYER_H

#include "types.h"
#include "text.h"

enum PlayerResult { PLAYER_UNKNOWN, PLAYER_BUSY, PLAYER_DONE, PLAYER_FAILED };

/** Moves the mouse on, closes talk boxes and answers questions; true while no command should run. */
bool player_busy(void);
/** `play on`: the script answers and closes talk boxes. */
bool player_plays(void);
/** Before the first call of a command. */
void player_begin(void);
PlayerResult player_command(const Text &name, const Text &text);
/** The say, prefer and refuse of the script belong to the place in the story: they are kept with a saved game. */
void player_keep_wishes(int slot);
void player_restore_wishes(int slot);
/** The game has ended and shows its menu. */
bool player_lost(void);
/** The tactical screen is open. */
bool player_in_battle(void);
/** Closes the battle.  Only before a saved game is loaded: the game has no menu there, a player would have to start the program again. */
void player_abandon_battle(void);
/** Why the last command failed. */
const char *player_problem(void);
void player_print_state(void);
/** For `watch`: the screen's number, mode, world, room and what is being said or asked, separated by tabs. */
void player_describe(char *out, int size);

#endif
