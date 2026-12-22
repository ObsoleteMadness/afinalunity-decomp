/** @file sprite.h
 *  @brief The game sprite (lib/sprite.cpp, 0xb8 bytes), as the object code creates and destroys it.
 *
 *  Allocated with `new (__FILE__, __LINE__) Sprite(...)` (util_alloc_zeroed, DOS 0x279a8) and
 *  freed with `delete` (sprite_destroy, then util_free). */
#ifndef TREK_SPRITE_H
#define TREK_SPRITE_H
#include "types.h"

void *util_alloc_zeroed(unsigned size, const char *file, int line);   /**< DOS 0x279a8 */
void util_free(void *data);

/** The sprite table of the away-mission screen (DOS 0x20fa10). */
extern byte g_game_sprites[];
/** Finds a sprite's animation data by id in a sprite table.  DOS 0x24e12 [inf] */
void *sprite_file_name(void *table, int id, int unknown);

struct Object;
struct WindowBackingStore;

/** Bits of Sprite::state. */
#define SPRITE_SHOWN 1
#define SPRITE_IS_SCALED 2            /**< drawn at Sprite::scale */
#define SPRITE_STOPPED 4           /**< the script has ended (EXIT, PAUS) */
#define SPRITE_FIXED_IMAGE 8       /**< shows an image given by the game (sprite_set_image) */
#define SPRITE_SPEAKING 0x10       /**< a speech image lies over the marked frame */
#define SPRITE_WAITING 0x20        /**< until wake_time */
#define SPRITE_NO_FILE 0x40        /**< the file is not its own */
#define SPRITE_SPEECH_ONLY 0x80    /**< only the speech image has to be drawn */

/** A length or distance of a sprite at its current scale. */
#define SPRITE_SCALE(sprite, n) ((sprite)->state & SPRITE_IS_SCALED ? ((n) * (sprite)->scale + 0x80) >> 8 : (n))

/** One point of a walk: animation, region and scale on arrival. */
struct SpriteWaypoint {
    int x, y;
    short direction;               /**< +0x08 one of the 12 walking animations [inf] */
    short reserved_0a;
    short region;                  /**< +0x0c */
    short scale;                   /**< +0x0e 256ths */
};

/** The walk a sprite is on (0x20 bytes). */
struct SpritePath {
    short x, y;                    /**< the feet */
    short width, height;           /**< +0x04 of the current frame */
    int next_waypoint;             /**< +0x08 */
    int waypoint_count;            /**< +0x0c */
    SpriteWaypoint *waypoints;     /**< +0x10 */
    int animation_group;           /**< +0x14 times 12 is added to the waypoint's direction */
    void (*on_complete)(Object *object);   /**< +0x18 */
    int callback_data;
};

/** An unpacked image kept for drawing. */
struct SpriteCache {
    int capacity;
    int reserved_04;
    short width, height;
    byte pixels[4];
};

class Sprite {
public:
    Sprite(void *data, int unknown);                     /**< DOS 0x23ce6 */
    ~Sprite();                                          /**< DOS 0x240f2 sprite_destroy */
    void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    void operator delete(void *p) { util_free(p); }
    byte reserved_00[0x14];                               /**< a sprite starts like a NewwinsWindow (newwins.h) */
    unsigned long flags;                                 /**< +0x14 WIN_* bits; 0x200: hidden */
    short inner_left, inner_top, inner_right, inner_bottom;
    short left, top, right, bottom;                      /**< +0x20 screen rectangle of the current frame */
    byte reserved_28[0xc];
    WindowBackingStore *saved;                           /**< +0x34 what is under it */
    unsigned long state;                                 /**< +0x38 SPRITE_* bits */
    unsigned long script_flags;                          /**< +0x3c set by the script (SETF, UNSE), read by the game */
    char *file;                                          /**< +0x40 the .SPR file */
    char *cursor;                                        /**< +0x44 the next block of the script */
    char *file_end;                                      /**< +0x48 */
    short image_width, image_height;                     /**< +0x4c size of the image in the file */
    short x, y;                                          /**< +0x50 middle of the bottom edge on the screen */
    short width, height;                                 /**< +0x54 size on the screen: the image's, scaled */
    byte *image;                                         /**< +0x58 the current image, packed */
    SpriteCache *cache;                                  /**< +0x5c an unpacked image */
    byte *cached_image;                                  /**< +0x60 the packed image it was made of */
    short mouth_x, mouth_y;                              /**< +0x64 set by MPOS [inf] */
    short speech_x, speech_y;                            /**< +0x68 place of the speech image drawn over the sprite */
    short speech_width, speech_height;                   /**< +0x6c */
    short offset_x, offset_y;                            /**< +0x70 of the frame from the sprite's position (RPOS) */
    short mark_x, mark_y, mark_width, mark_height;       /**< +0x74 the frame remembered by MARK, under the speech images */
    short mark_image_width, mark_image_height;           /**< +0x7c */
    short mark_offset_x, mark_offset_y;                  /**< +0x80 */
    byte *mark_image;                                    /**< +0x84 */
    int *animations;                                     /**< +0x88 offsets of the animations from the LIST block */
    int animation;                                       /**< +0x8c -1 for none */
    int frame;                                           /**< +0x90 images shown since the animation began */
    int animation_count;                                 /**< +0x94 */
    int scale;                                           /**< +0x98 256ths, used with SPRITE_IS_SCALED */
    int wake_time;                                       /**< +0x9c game clock at which the script goes on */
    void *sound;                                         /**< +0xa0 */
    Object *object;                                      /**< +0xa4 what the sprite stands for */
    short last_x, last_y;                                /**< +0xa8 of the object before its last step */
    int region;                                          /**< +0xac the walk region it is in */
    SpritePath *path;                                    /**< +0xb0 where it is walking, or 0 */
    Sprite *next_sprite;                                 /**< +0xb4 the list g_sprite_head */
};

typedef char check_sizeof_Sprite[sizeof(Sprite) == 0xb8 ? 1 : -1];

#endif
