/** @file sprite.h
 *  @brief The game sprite (lib/sprite.cpp, 0xb8 bytes), as the object code creates and destroys it.
 *
 *  Allocated with `new (__FILE__, __LINE__) Sprite(...)` (util_alloc_zeroed, DOS 0x279a8) and
 *  freed with `delete` (sprite_destroy, then util_free). */
#ifndef TREK_SPRITE_H
#define TREK_SPRITE_H
#include "types.h"
#include "window.h"

/** What sprite_update_all does with the sprites that walk (g_window_sprite_mode); 5 and 6 walk like 1. */
enum SpriteUpdate {
    SPRITES_REST = 0,              /**< walkers stand still, crew in the resting animation */
    SPRITES_WALK = 1,
    SPRITES_FACE_PATH = 2,         /**< walkers turn to their next point without moving */
    SPRITES_FACE_PATH_IDLE = 3,    /**< the same, but only those that are not in a walking animation [inf] */
    SPRITES_HOLD = 4               /**< walkers stay as they are */
};

/** File kinds of sprite_file_name: .SPR, .SPC, .SPT. */
enum { SPRITE_FILE_SPR = 0, SPRITE_FILE_SPC = 1, SPRITE_FILE_SPT = 2 };

struct AudioSample;
#include "sprite_table.h"

struct Object;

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
    short untouched_after_direction;   /**< +0x0a */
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
    int untouched_after_capacity;   /**< +0x04 */
    short width, height;
    byte pixels[4];
};

/** Animations of a person's sprite (.spt).  A walk is animation_group * 12 + the direction of the step. */
enum PersonAnimation {
    ANIM_AIMS = 0xc,               /**< plus a WalkDirection: fires a phaser that way */
    ANIM_ON_PAD = 0x18,
    ANIM_TALK = 0x1e, ANIM_TALK_IDLE = 0x20, ANIM_TALK_END = 0x4d,
    ANIM_TURN_RIGHT = 0x29, ANIM_TALK_RIGHT = 0x25, ANIM_IDLE_RIGHT = 0x24, ANIM_TURN_BACK_FROM_RIGHT = 0x21,
    ANIM_TURN_LEFT = 0x2a, ANIM_TALK_LEFT = 0x2f, ANIM_IDLE_LEFT = 0x2e, ANIM_TURN_BACK_FROM_LEFT = 0x1b,
    ANIM_STANDING = 0x4e
};
#define ANIMATION_GROUP 12              /**< animations in a group: one for each direction of a clock face */

/** Bits of Sprite::script_flags: the script sets and clears them. */
#define SCRIPT_CAN_SPEAK 1              /**< talks with its own animations */
#define SCRIPT_IDLE_IS_3 2              /**< a speaker of a conversation rests with animation 3 */
#define SCRIPT_IDLE_IS_1 4              /**< with animation 1 */
#define SCRIPT_OF_PERSON 0x10           /**< stands or walks as a person: PersonAnimation */

/** NewwinsWindow::layer of some sprites: the window list is sorted by it. */
enum SpriteLayer {
    LAYER_CURSOR = -2000,          /**< cursors and marks */
    LAYER_VIEWSCREEN = -1500,      /**< the bridge's main screen; what it shows is at -1501 */
    LAYER_TRANSPORTER = -1005,     /**< the transporter's map; its blip and markers are at -1006 and -1007 */
    LAYER_DOOR = -1000,
    LAYER_TITLE = -100,
    LAYER_BACKDROP = 10,
    LAYER_CONTACT = 1000           /**< a face on the view screen, the advice sprite */
};

/** A picture on the screen run by a script; it is a window to the window code. */
class Sprite : public NewwinsWindow {
public:
    Sprite(char *file, int saves_background);                     /**< DOS 0x23ce6 */
    ~Sprite();                                          /**< DOS 0x240f2 sprite_destroy */
    void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    void operator delete(void *p) { util_free(p); }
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
    AudioSample *sound;                                         /**< +0xa0 */
    Object *object;                                      /**< +0xa4 what the sprite stands for */
    short last_x, last_y;                                /**< +0xa8 of the object before its last step */
    int region;                                          /**< +0xac the walk region it is in */
    SpritePath *path;                                    /**< +0xb0 where it is walking, or 0 */
    Sprite *next_sprite;                                 /**< +0xb4 the list g_sprite_head */
    int has_path();   /**< DOS 0x3cc3c: Whether a crew member's sprite is walking a path. */
    void pause_walk();   /**< DOS 0x3cc8c: Holds a sprite on its path. [inf] */
    void stop_walk();   /**< DOS 0x3cc74: Takes a sprite off its path. [inf] */
    void clear_field();   /**< DOS 0x62bbc: Reset the sprite field at offset 0x8c to the engine sentinel. */
    char *get_data();   /**< DOS 0x62b7c: Read the sprite data pointer stored at offset 0x40. */
    void set_object(Object *object);   /**< DOS 0x62b9c: Attach an object to the sprite at offset 0xa4. */
    int get_state_flags();   /**< DOS 0x20d10: A sprite's animation flags (+0x3c). */
    Object *get_object();   /**< DOS 0x20cec: The object a sprite stands for (+0xa4). */
    void show_sprite();   /**< DOS 0x20d30: Shows a sprite again (undoes sprite_hide) and has it drawn. */
    void cache_image(byte *image,int always);   /**< DOS 0x261bc: Unpacks an image into the sprite's cache, unless it is there already or is packed in... */
    void free_path();   /**< DOS 0x24d94: Ends a sprite's walk. */
    int get_animation();   /**< DOS 0x275d0: The number of a sprite's animation. */
    int get_flags();   /**< DOS 0x142c8: Returns the field at +0x38 of a sprite record (its flag word). */
    int get_height();   /**< DOS 0x27618: The height of a sprite on the screen. */
    short *get_hot_spot();   /**< DOS 0x3dcb0: Returns the address of the sprite's hot spot (+0x64). */
    char *get_pixels();   /**< DOS 0x3dc90: Returns the address of the sprite's picture (+0x58). */
    int get_region();   /**< DOS 0x4015c: Returns the field at +0xac of a record. */
    int get_scale();   /**< DOS 0x275f4: The scale of a sprite in 256ths. */
    char *get_script_position();   /**< DOS 0x142a8: Returns where a sprite is in its script (+0x44, the next block). */
    int get_width();   /**< DOS 0x2763c: The width of a sprite on the screen. */
    int get_sprite_x();   /**< DOS 0x42ec0: Returns the sprite's x on the screen. */
    int get_sprite_y();   /**< DOS 0x42e9c: Returns the sprite's y on the screen. */
    void grab_picture(short *picture,WindowBackingStore **saved);   /**< DOS 0x24809: Copies what a sprite looks like to a picture, by drawing it on an empty rectangle and... */
    void hide_sprite();   /**< DOS 0x24090: Hides a sprite and stops its sound. */
    void place_at(int x,int y,int);   /**< DOS 0x2421e: Puts a sprite with its feet at (x, y), in the middle of the screen when either is not... */
    void run_script();   /**< DOS 0x25029: Runs a sprite's script from its cursor until a block stops it. */
    void set_animation(int animation);   /**< DOS 0x24492: Starts another animation of a sprite, unless it is already running. */
    void set_file(char *file);   /**< DOS 0x23f6b: Gives a sprite the data of a .SPR file in memory. */
    void set_image(short *image);   /**< DOS 0x24ab5: Has a sprite show a given image (short width, height, then pixels) instead of its... */
    void set_path(int count,SpriteWaypoint *points,int perspective);   /**< DOS 0x24b72: Has a sprite walk along the given points, from its place to the first. */
    void set_path_callback(int data,void (*on_complete)(Object *));   /**< DOS 0x24de3: Sets the function that is called when a sprite has walked its path. */
    void set_scale(int scale);   /**< DOS 0x24749: Sets the scale of a sprite in 256ths; anything not between 1 and 255 is full size. */
    void share_file(Sprite *other);   /**< DOS 0x24025: Gives a sprite the file, animations and place in the script of another. */
    void step_script();   /**< DOS 0x2619f: Runs a sprite's script to the next stop. */
    void update_object();   /**< DOS 0x24f2f: Gives the object of a sprite its position and size. */
    int get_frame();   /**< DOS 0x6a910: Returns the sprite's current animation frame (+0x90). */
    short *get_frame_offset();   /**< DOS 0xabcc4: Returns the address of offset_x, offset_y. */
    short *get_last_position();   /**< DOS 0xabce4: Returns the address of last_x, last_y. */
};

typedef char check_sizeof_Sprite[DOS_SIZE(Sprite, 0xb8) ? 1 : -1];


/* functions of sprite */
class NewwinsWindow;
struct WinHandler;
void dbgmenu_tools_start_frame_grabs(void);
void screen_update_frame(void);
int sprite_draw(NewwinsWindow *,WinHandler *handler);
void sprite_free_names(void);
void sprite_load_names(void);
#endif
