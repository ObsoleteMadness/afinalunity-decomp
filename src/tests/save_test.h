/** @file save_test.h
 *  @brief The tests of the saved games. */
#ifndef TREK_TESTS_SAVE_H
#define TREK_TESTS_SAVE_H
#include <string>

/** Saves a new and a changed game in @p work, loads and saves them again. */
void save_test(const std::string &work);
/** Loads savegame.2, which another computer wrote, and saves it as savegame.3. */
bool resave_test(const std::string &work);

#endif
