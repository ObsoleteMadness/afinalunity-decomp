/** @file sprite.h
 *  @brief The game sprite (lib/sprite.cpp, 0xb8 bytes), as the object code creates and destroys it.
 *
 *  Only the members the hand-merged modules call are declared; the sprite's fields are still read through the draft code
 *  (lib/sprite_near*.cpp).  Allocated with `new (__FILE__, __LINE__) Sprite(...)` (util_alloc_zeroed, DOS 0x279a8) and
 *  freed with `delete` (sprite_destroy, then util_free). */
#ifndef TREK_SPRITE_H
#define TREK_SPRITE_H
#include "types.h"

void *util_alloc_zeroed(unsigned size, const char *file, int line);   /**< DOS 0x279a8 */
void util_free(void *data);

/** The sprite table of the away-mission screen (DOS 0x20fa10). */
extern byte g_game_sprites[];
/** Finds a sprite's animation data by id in a sprite table.  DOS 0x24e12 [inf] */
void *sprite_24e12(void *table, int id, int unknown);

class Sprite {
public:
    Sprite(void *data, int unknown);                     /**< DOS 0x23ce6 */
    ~Sprite();                                          /**< DOS 0x240f2 sprite_destroy */
    void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    void operator delete(void *p) { util_free(p); }
    byte unknown_00[0x14];
    unsigned long flags;                                 /**< +0x14 0x200: hidden from picking [inf] 0x37607 */
    byte unknown_18[8];
    short left, top, right, bottom;                      /**< +0x20 screen rectangle of the current frame */
    byte unknown_28[0x90];
};

#endif
