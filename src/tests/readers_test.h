/** @file readers_test.h
 *  @brief The tests by name. */
#ifndef TREK_TESTS_READERS_H
#define TREK_TESTS_READERS_H
#include <string>
#include <vector>

/** Runs a reader test; false when there is none of that name. */
bool readers_test(const std::string &name, const std::string &game);
std::vector<std::string> readers_names(void);

#endif
