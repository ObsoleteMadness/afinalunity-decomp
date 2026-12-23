/** @file game_data.h
 *  @brief The initial values of the game's global tables, read from the player's own copy of the original program.
 *
 *  The DOS build links the data segment of STTNG.OVL as it is.  The other platforms define each global in game_data_table.cpp
 *  (written by tools/src/game_data.py), without its values: a layout says what each one holds, and game_data_load fills it from
 *  STTNG.OVL, turning the addresses of the DOS program into pointers of this one.  No game data is in the source code. */
#ifndef GAME_DATA_H
#define GAME_DATA_H

/** A global variable.  Its layout is a list of `<count><kind>`: b, h, i, q are numbers of 1, 2, 4 and 8 bytes, p a pointer to data,
 *  f a pointer to a function, and `<count>(...)` a repeated group. */
struct GameVariable {
    unsigned address;       /**< in the DOS program */
    void *storage;
    const char *layout;
    unsigned char filled;   /**< it has a value to load; the others start as zero */
};
/** A function that the tables point to. */
struct GameFunction {
    unsigned address;       /**< in the DOS program */
    void (*function)(void);
};

/** Both are in the order of their addresses. */
extern const GameVariable game_variables[];
extern const int game_variable_count;
extern const GameFunction game_functions[];
extern const int game_function_count;

/** Fills the game's globals from STTNG.OVL.  Returns 0, or what went wrong. */
const char *game_data_load(const char *program_file);
#endif
