/** @file sprite_table.h
 *  @brief The class of the one object that runs all sprites (lib/sprite.cpp).
 *
 *  The original passes the object's address as `this` to these functions, but none of them reads it: the sprites are on the
 *  window lists.  The class name is ours; the program holds no allocator tag for it. [asm] */
#ifndef TREK_SPRITE_TABLE_H
#define TREK_SPRITE_TABLE_H

class Sprite;
class SpriteTable {
public:
    char *file_name(int id,unsigned kind);   /**< DOS 0x24e12: The file name of sprite number id: its name of SPRITE.LST and .SPR, .SPC (kind 1) or... */
    void update_all(int mode);   /**< DOS 0x2678a: Advances active sprite animations and movement paths. */
    void shift_clock(int amount);   /**< DOS 0x2754c: Moves the waiting times of all sprites after the game clock was put back. */
    void wait_animation(Sprite *sprite);   /**< DOS 0x27589: Runs the window events until the sprite's animation is finished. */
};
extern SpriteTable g_sprite_table;   /**< DOS 0x20fa10 */

#endif
