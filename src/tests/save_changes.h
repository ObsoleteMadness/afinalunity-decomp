/** @file save_changes.h
 *  @brief What the tests of the saved games change before they save.  The SDL and the DOS tests share it, so it is written for Watcom 10. */
#ifndef TREK_TESTS_SAVE_CHANGES_H
#define TREK_TESTS_SAVE_CHANGES_H

/** The menu's names of the nine slots. */
void save_name_slots(void);
/** Plays some of the story by hand: worlds visited, objects moved and changed, doors opened, conversations, an away team
 *  with things to carry, a trigger.
 *  @return 0 when a world could not be loaded */
int save_change_the_world(void);

#endif
