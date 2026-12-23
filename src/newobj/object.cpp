/** @file object.cpp
 *  @brief newobj\object.cpp: the object database: diffs (what changed since the story began) and unloading.
 *
 *  Merged from the DOS (STTNG.OVL) and Mac (TrekGame.ppc) decompiles.  Each function below was read in both builds; the logic matched, and the
 *  differences were the debug traces (see trace.h), addresses of globals, struct field access, and compiler temporaries.
 *  Evidence tags: [dec] read in the decompile of both builds. */

#include "codes.h"
#include "platform.h"
#include "lists.h"
#include "types.h"
#include "diff.h"
#include "loader.h"
#include "object.h"
#include "results.h"
#include "sprite.h"
#include "trace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern byte g_text_object_struct[];  /**< DOS 0x103b4c */

int config_error_exit_code();
void sttng_fatal_error(int code, char *message, int unused);

/** 1 when any of `bits` is set in `value`, as a 0/1 value the original keeps in a temporary. */
#define IS_SET(value, bits) (((value) & (bits)) ? 1 : 0)
void sprite_free_path(void *sprite);
void sprite_set_animation(void *sprite, int anim);

/** Logs a fatal error and stops the game, as each of object.cpp's checks does. */
#define object_fatal(message, line)                                                \
    trace("%s\n", message);                                                        \
    trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\newobj\\object.cpp", line); \
    sttng_fatal_error(0, message, config_error_exit_code())

/* ---- what this file needs from the rest of the engine ---- */
void  object_queue_op(Object *o, int op);              /**< 0xaa4bf */
void  result_free_entry_list(void *entries);           /**< 0xa50f3 */
void  mem_free(void *p, const char *file, int line);/**< 0x27714 */

/** A window sprite (newwins.cpp); only its destructor is needed here. */
class GameWindow {
public:
    ~GameWindow();                                       /**< DOS 0x1af91 */
    void operator delete(void *p) { util_free(p); }
    GameWindow(void *parent, int left, int top, int right, int bottom, int unknown);   /**< DOS 0x1ae45 */
    void *operator new(unsigned size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    byte reserved_00[0x14];
    byte flags;                                          /**< +0x14 bit 8: redraw [inf] */
    byte flags_15;                                       /**< +0x15 bit 2: set for an object that is neither visible (0x20) nor 0x80 [inf] */
    byte reserved_16[0x22];
};
extern void   *g_loaded_objects;                       /**< DOS 0x2115b0, Mac 0x100032d8: list of loaded objects */

struct LoadedObjectNode {
    Object *object;
    LoadedObjectNode *previous;
    LoadedObjectNode *next;
};

void *mem_alloc(unsigned size, const char *tag, const char *file, int line);   /**< DOS 0x276ec */
extern void *g_alerts;                                 /**< DOS 0x2115b4 list of ObjectAlert */
Object *object_find_loaded(int id);                    /**< DOS 0xa9023 */

/** An alert record of object_alert_add (tag "ALERT"). */
struct ObjectAlert {
    int value;            /**< +0x00 */
    int owner;            /**< +0x04 */
    char raised;          /**< +0x08 */
    byte _pad09[3];
};

int config_error_exit_code();
void sttng_fatal_error(int code, char *message, int unused);
extern dword g_game_clock;                              /**< DOS 0x159554 0x123 units = 1 second */
unsigned object_perform_action(Object *object, char action, int who, int other, int x, int y);   /**< DOS 0xa92ee */

/** A point of the galaxy map (sector coordinates 0..0x9f). */
struct GalaxyPoint {
    int x, y, z;
};

/** A move of an object across the galaxy map, in a straight line over `duration` clock units. */
struct GalaxyMove {
    int id;               /**< +0x00 the object */
    int start;            /**< +0x04 the clock when it started */
    int duration;         /**< +0x08 */
    GalaxyPoint from;     /**< +0x0c */
    GalaxyPoint to;       /**< +0x18 */
};

extern void *g_galaxy_moves;                           /**< DOS 0x2115cc list of GalaxyMove */

char object_test_flag(Object *object, dword mask);
int awaycurs_depth_scale_at(char mode, int x, int y, dword *region, int *scale);   /**< DOS 0x3fa61 [inf] mode 1: enter the region; mode 2: the region's sprite scale */
void sprite_set_scale(void *sprite, int scale);            /**< DOS 0x24749 [inf] sets the sprite's scale (0x100 = 1) */
void sprite_place(void *sprite, int x, int y, dword region);   /**< DOS 0x2421e [inf] places the sprite */
void sprite_hide(void *sprite);                       /**< DOS 0x24090 */
class Sprite;
void newwins_sprite_show(Sprite *sprite);                      /**< DOS 0x20d30 */
void bridge_sprite_set_object(Sprite *sprite, Object *object);       /**< DOS 0x62b9c */
class NewwinsWindow;
void newwins_set_layer(NewwinsWindow *sprite, int depth);          /**< DOS 0x124b8 [inf] sets the drawing depth */
extern NewwinsWindow g_main_window;                           /**< DOS 0x18aa44 */

extern void *g_mono_window;                            /**< DOS 0x20fc58 the mono-monitor debug window; 0 = none */
void mono_window_from_template(void *window, char *text);              /**< DOS 0x2d33a [inf] prints in a debug window */
void mono_menu_modal_loop();                           /**< DOS 0x2c2ce */

/* ---- object_perform_action ---- */
unsigned result_run_entries(CTX *ctx, void *entries);  /**< DOS 0xa26ec */
void object_queue_delayed(CTX *ctx, int queue);       /**< DOS 0xaa8fa */
void object_talk_fallback(int speaker, Object *object);   /**< DOS 0xaaf8e */
void object_fire_phaser(Object *shooter, Object *target); /**< DOS 0xab55e */
void result_move_object(Object *object, int unknown);  /**< DOS 0xa52f8 */
char result_within_distance(int distance, int x1, int y1, int x2, int y2);   /**< DOS 0xa58e2 */
void talk_dispatch_line(int world, Object *object, int speaker, char *text, int value4, int value8, int value0);   /**< DOS 0xafd5f */
char *lib3d_stock_fail_line(int kind, int who, int flags);   /**< DOS 0xb0874 */
void awaycurs_idle_cursor_timer(char busy);                        /**< DOS 0x3db6a [inf] shows or hides the busy cursor */
int awayteam_walk_to(Object *walker, void *to, void (*done)(void *walker));   /**< DOS 0x3c405 [inf] starts a walk; 0 when already there */
void load_screen(int screen, char restoring);          /**< DOS 0xa139a */
void away_ui_build();                                  /**< DOS 0x3b13f */

extern int g_action_depth;                             /**< DOS 0x2115ac 1 while object_perform_action runs (it nests) */
extern int g_action_who;                               /**< DOS 0x2115bc the actor of the outermost action */
extern Object *g_action_object;                        /**< DOS 0x2115c0 the object of the outermost action */

/** A walk target, as the walker (DOS 0x3c405) takes it. */
struct WalkPoint {
    short x, y;
};

/** True when an object id's world (its high word) has its scripts run in the current world: its own world, world 0 (the
 *  ship), 0x5f (the crew), or any world while on the ship (0) or past the away missions (above 9). */
#define IN_SCRIPT_WORLD(id) \
    (((id) >> 16) == g_vmstate->world || g_vmstate->world == 0 || g_vmstate->world > 9 || ((id) >> 16) == 0 || ((id) >> 16) == 0x5f)

/** Prints an action context on the debug monitor. */
#define TRACE_CTX(context)                                        \
    {                                                             \
        CTX *c;                                                   \
                                                                  \
        c = (context);                                            \
        trace("CTX: my %lx ", c->my != 0 ? c->my->id : -1);       \
        trace("action %d ", c->action);                           \
        trace("other %x ", c->other);                             \
        trace("who %x ", c->who);                                 \
        trace("x,y %hd, %hd ", c->x, c->y);                       \
    }

extern void *g_action_queue;                           /**< DOS 0x2115c4 the pending object operations (object_queue_op) */
extern void *g_delayed_actions;                        /**< DOS 0x2115c8 actions waiting to run (queue 0) */

/** Operations of object_queue_op. */
enum QueueOp {
    QUEUE_RUN_DELAYED = 0,   /**< run the delayed actions whose actor is the object */
    QUEUE_RUN = 1,           /**< run and empty the object queue */
    QUEUE_FLUSH = 2,         /**< drop the delayed actions whose actor is the object (and stand its sprite) */
    QUEUE_CLEAR = 3          /**< drop every queued action */
};

extern int g_crew_rank[9];                             /**< DOS 0x168448 crew ids in order of command: 0, 1, 2, 6, 5, 4, 3, 7, 8 */

void screen_load_crew_and_inventory();                 /**< DOS 0xa248e */

/** The speech of a description line, passed through to talk_dispatch_line. */
struct SpeechRef {
    int value0;           /**< +0x00 talk_dispatch_line's last argument */
    int value4;           /**< +0x04 its fifth */
    short value8;         /**< +0x08 its sixth */
};

/** An entry of Object::descriptions: the line an object's description gives when one of up to 15 crew members looks. */
struct ObjectDescription {
    byte speakers[15];    /**< +0x00 the crew members who say this line */
    char text[0x99];      /**< +0x0f */
    SpeechRef speech;     /**< +0xa8 */
};

void talk_dispatch_line(int world, Object *object, int speaker, char *text, int value4, int value8, int value0);   /**< DOS 0xafd5f */
char *lib3d_stock_fail_line(int kind, int who, int flags);                                           /**< DOS 0xb0874 */
extern int g_replay_recording;                              /**< DOS 0x1683c0 cleared while a stock line is said [inf] */

/** The animation state newwins_sprite_get_object returns for a sprite [inf]. */
struct SpriteAnim {
    byte reserved_00[0xc];
    short frame;          /**< +0x0c */
    short reserved_0e;
    int x;                /**< +0x10 */
    int y;                /**< +0x14 */
};

int sprite_get_x(Sprite *sprite);                        /**< DOS 0x42ec0 [inf] the sprite's x */
int sprite_get_y(Sprite *sprite);                        /**< DOS 0x42e9c [inf] the sprite's y */
void sprite_place(void *sprite, int x, int y, int region);
struct Object;
Object *newwins_sprite_get_object(Sprite *sprite);
void voice_play(char *name, int wait);                /**< DOS 0x43197 */
extern short g_crew_hurt_voice[9];                     /**< DOS 0x16846c the voice line each crew member says when hit; -1 = none */
unsigned result_run_entries(CTX *ctx, void *entries);  /**< DOS 0xa26ec */
void awayteam_current_person_set(int next);                      /**< DOS 0x36f51 */

/** A screen point (phasanim.cpp); its members are out of line in this unoptimised build. */
class ScreenPoint {
public:
    ScreenPoint();                                       /**< DOS 0x42e6c */
    ~ScreenPoint() {}                                    /**< trivial: the original keeps each constructor's result beside the object */
    void set_x(short x);                                 /**< DOS 0x42df4 */
    void set_y(short y);                                 /**< DOS 0x42dd8 */
    short get_x();                                       /**< DOS 0x42e30 */
    short get_y();                                       /**< DOS 0x42e10 */
    short x, y;
};

short *sprite_get_hot_spot(Sprite *sprite);                   /**< DOS 0x3dcb0 [inf] the sprite's hot spot */
int sprite_get_flags(Sprite *sprite);                        /**< DOS 0x142c8 [inf] the sprite's flags (2 = scaled, 4 = done) */
int sprite_get_scale(void *sprite);                        /**< DOS 0x275f4 [inf] the sprite's scale (256 = 1) */
int sprite_get_height(void *sprite);                        /**< DOS 0x27618 [inf] the sprite's height */
int awayteam_sprite_has_path(Sprite *sprite);
void bridge_sprite_clear_field(Sprite *sprite);
void tricord_phaser_origin(Sprite *sprite, Object *shooter, ScreenPoint *muzzle, int *frame, int direction);
int transprm_sprite_frame(Sprite *sprite);                      /**< DOS 0x6a910 [inf] the sprite's current frame */
void newwins_run_window_events(NewwinsWindow *window, int mode);
void screen_update_frame();
struct DosSample;
DosSample *sound_open_stream(int cue, char *name, signed char loop, int loop_offset, int volume);
char sound_is_playing(void *sample);                   /**< DOS 0x225b8 */
void sound_free_sample(void *sample);                  /**< DOS 0x221b8 */
extern int g_sound_volume;                           /**< DOS 0x102ac4 */
extern byte g_phaser_beam[];                           /**< DOS 0x2101c0 the phaser beam's state (byte +0x1a: still drawing) */
extern NewwinsWindow g_main_window;                           /**< DOS 0x18aa44 */
void phasanim_start_beam(void *beam, ScreenPoint *from, ScreenPoint *to);
GameWindow *phasanim_open_beam_window(ScreenPoint *from, ScreenPoint *to);
void newwins_set_layer(NewwinsWindow *sprite, int depth);
int newwins_get_layer(void *sprite);                       /**< DOS 0x20d78 [inf] the sprite's depth */
void awayteam_sprite_pause_walk(void *sprite);
void awayteam_sprite_stop_walk(void *sprite);
struct PhaserBeam;
void phasanim_draw_beam(PhaserBeam *beam, char defer_next_draw);
void sprite_update_all(void *table, int unused);

/** Scales a sprite offset by the sprite's scale (256 = 1, rounded) when the sprite is scaled. */
#define SPRITE_SCALED(sprite, value) \
    ((sprite_get_flags(sprite) & 2) ? ((value) * sprite_get_scale(sprite) + 0x80) / 256 : (value))

bool diff_object_has_any(int id);
void object_rebuild_presence(Object *object);

/* Defined later in this file, in the original link order. */
bool object_is_required(int id);
byte object_byte_1a(byte *state);
byte *object_sprite_70(Sprite *sprite);
byte *object_address_a8(Sprite *block);

/** @brief Adds an alert for `owner` and returns its flag.
 *  @note [asm] DOS 0xa7748. Never called in the DOS build. */
char *object_alert_add(int owner, int value)
{
    ObjectAlert *alert;

    alert = (ObjectAlert *)mem_alloc(sizeof(ObjectAlert), "ALERT", "..\\newobj\\object.cpp", 0xbb);
    alert->value = value;
    alert->owner = owner;
    alert->raised = 0;
    g_alerts = lists_push_front(g_alerts, alert);
    return &alert->raised;
}

/** @brief Frees the alerts of `owner`.
 *  @note [asm] DOS 0xa77b4. Never called in the DOS build; the freed alerts stay in the list. */
void object_alert_free(int owner)
{
    ListNode *node;
    ObjectAlert *alert;

    for (node = (ListNode *)g_alerts; node; node = node->next) {
        alert = (ObjectAlert *)node->data;
        if (alert->owner == owner) {
            mem_free(node->data, "..\\newobj\\object.cpp", 0xd0);
        }
    }
}

/** @brief Tests an object's flags against `mask`, loading the object for the test if needed; -1 if there is no such object.
 *  @note [asm] DOS 0xa780d. Never called in the DOS build. */
int object_test_flags(int id, dword mask)
{
    char loaded;
    char result;
    Object *object;

    loaded = 0;
    object = object_find_loaded(id);
    if (object == 0) {
        object = object_load(id);
        loaded = 1;
    }
    if (object == 0) {
        trace("Invalid object id %lx\n", id);
        return -1;
    }
    result = (object->flags.packed & mask) ? (char)1 : (char)0;
    if (loaded) {
        object->unload();
    }
    return result;
}

/** @brief Lists the loaded objects that can do `ability`: 0x20 tests Object::flags, every other value Object::abilities.
 *  @note [asm] DOS 0xa78a5. The switch names each ability bit the game uses. */
void *object_who_can(dword ability)
{
    Object *object;
    ListNode *node;
    void *list;

    list = 0;
    if (g_loaded_objects == 0) {
        return 0;
    }
    for (node = (ListNode *)g_loaded_objects; node; node = node->next) {
        object = (Object *)node->data;
        switch (ability) {
        case 0x20:
            if (object->flags.packed & ability) {
                list = lists_push_front(list, object);
            }
            break;
        case 0:
        case 0x100:
        case 0x200:
        case 0x400:
        case 0x800:
        case 0x1000:
        case 0x2000:
        case 0x4000:
        case 0x8000:
        case 0x10000:
        case 0x20000:
        case 0x40000:
        case 0x80000:
        case 0x100000:
        default:
            if (object->abilities & ability) {
                list = lists_push_front(list, object);
            }
            break;
        }
    }
    return list;
}

/** @brief Loads an object's resource, then applies the saved state and counters.
 *  @note [dec] DOS 0xa7a3b, Mac 0x166d08. Both initialize and link a
 *  new object before loading phaser data. Rebuilding presence also runs
 *  when the object is already loaded. Mac omits the DOS debug traces.
 *  @note [asm] DOS 0xa7a3b. The original tests the new object for null again after linking it, around the phaser data only. */
Object *object_load(int id)
{
    char filename[80];
    Object *object;

    object = object_find_loaded(id);
    if (object) {
        object_rebuild_presence(object);
        return object;
    }
    sprintf(filename, "o_%06x.bst", id);
    object = loader_load_object_file(filename);
    if (object == 0) {
        trace("Couldn't load object id %d  (file:%s)\n", id, filename);
        return 0;
    }
    object->signature = 0x424f214a;
    object->id = id;
    object->phaser = 0;
    object->sprite = 0;
    object->spriteKind = -1;
    g_loaded_objects = lists_push_front(g_loaded_objects, object);
    if (object) {
        if (g_vmstate->phaser_map == 0) {
            g_vmstate->phaser_map = loader_load_phaser_map(0);
        }
        if (object_is_required(object->id)) {
            trace("Loading phaser data for object %lx\n", object->id);
            object->phaser = loader_load_phaser_file(object->id);
        }
    }
    if (diff_object_has_any(object->id)) {
        trace("Applying diff to object %lx\n", object->id);
        object->apply_diffs();
    }
    if (object_has_counter_diff(object->id)) {
        trace("Applying result counter diff to object %lx\n", object->id);
        object->restore_counters();
    }
    object_rebuild_presence(object);
    return object;
}

/** @brief Runs the TIMER entry of each timed object whose deadline has passed, and sets its next deadline.
 *  @note [asm] DOS 0xa7be9. */
void object_timer_tick()
{
    Object *object;
    ListNode *node;
    int i;

    if (g_vmstate->lists[L_TIMED]) {
        for (i = 0; (node = lists_nth(g_vmstate->lists[L_TIMED], i)) != 0; ++i) {
            object = (Object *)node->data;
            if ((int)g_game_clock >= object->timerDeadline) {
                trace("Executing timed result on object %lx\n", object->id);
                object->timerDeadline = g_game_clock + object->timer * 0x123;
                object_perform_action(object, 3, g_vmstate->selectedId, -1, -1, -1);
            }
        }
    }
}

/** @brief Moves each object of g_galaxy_moves along its line; a finished move is placed at its end, freed, and ends this tick.
 *  @note [asm] DOS 0xa7cad. Positions outside 0..0x9f are a fatal error. */
void object_move_in_galaxy()
{
    double fraction;
    int elapsed;
    Object *object;
    ListNode *node;
    GalaxyMove *move;
    int i;

    if (g_galaxy_moves) {
        for (i = 0; (node = lists_nth(g_galaxy_moves, i)) != 0; ++i) {
            move = (GalaxyMove *)node->data;
            object = object_find(move->id);
            if (object == 0) {
                sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
            }
            elapsed = g_game_clock - move->start;
            if (elapsed >= move->duration) {
                *(GalaxyPoint *)&object->universeX = move->to;
                g_galaxy_moves = lists_remove(g_galaxy_moves, move);
                util_free(move);
                return;
            }
            fraction = (double)elapsed / move->duration;
            double dx = (move->to.x - move->from.x) * fraction;
            double dy = (move->to.y - move->from.y) * fraction;
            double dz = (move->to.z - move->from.z) * fraction;
            object->universeX = (int)dx + move->from.x;
            object->universeY = (int)dy + move->from.y;
            object->universeZ = (int)dz + move->from.z;
            if (object->universeX < 0 || object->universeX > 0x9f) {
                sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
            }
            if (object->universeY < 0 || object->universeY > 0x9f) {
                sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
            }
            if (object->universeZ < 0 || object->universeZ > 0x9f) {
                sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
            }
        }
    }
}

/** @brief Brings an object's presence on the current screen up to date after a change: the action-square, stunned, inventory,
 *  0x90/0x94/0x9c/0xa0 and timed lists of the world state, and the object's sprite (a game sprite for an animated object, a
 *  window for a plain hot spot), which it creates, places or destroys.
 *  @note [asm] DOS 0xa7eac. */
void object_rebuild_presence(Object *object)
{
    if (object->walkType == 3 && object->screen == g_vmstate->screen && IS_SET(object->flags.packed, 0x20)) {
        if (!lists_find_node(g_vmstate->lists[L_ACTION_SQUARES], object)) {
            trace("Object %lx added to action square list\n", object->id);
            g_vmstate->lists[L_ACTION_SQUARES] = lists_append(g_vmstate->lists[L_ACTION_SQUARES], object);
        }
        if (!g_vmstate->flag0) {
            Object *other;
            ListNode *node;

            awaycurs_depth_scale_at(1, object->x, object->y, &object->region, 0);
            for (node = (ListNode *)g_vmstate->awayTeam; node;) {
                other = (Object *)node->data;
                if (object->region == other->region) {
                    node = node->next;
                    object_queue_op(other, 2);
                    object_perform_action(object, 0, other->id, -1, -1, -1);
                } else {
                    node = node->next;
                }
            }
        }
    }
    if (IS_SET(object->flags.packed, 0x8000)) {
        if (!lists_find_node(g_vmstate->lists[L_STUNNED], object)) {
            g_vmstate->lists[L_STUNNED] = lists_append(g_vmstate->lists[L_STUNNED], object);
        }
    } else {
        if (lists_find_node(g_vmstate->lists[L_STUNNED], object)) {
            g_vmstate->lists[L_STUNNED] = lists_remove(g_vmstate->lists[L_STUNNED], object);
        }
    }
    if ((object->id >> 16) == g_vmstate->world && object->screen == g_vmstate->screen && IS_SET(object->flags.packed, 0x20)
        && !object_test_flag(object, 0x40) && g_vmstate->world != -1) {
        if (object->sprite == 0 && object->id > 0xf) {
            if (object->spriteId != -1 && object->spriteId != -2 && object->x != -1) {
                object->sprite = new ("..\\newobj\\object.cpp", 0x218) Sprite(sprite_file_name(g_game_sprites, object->spriteId, 0), 1);
                if (object->sprite == 0) {
                    trace("Couldn't construct sprite!\n");
                } else {
                    object->spriteKind = 1;
                }
            }
            int left = object->x - object->width / 2;
            int top = object->y - object->height;
            int right = object->x + object->width / 2;
            int bottom = object->y;

            if (left > 0 && top > 0 && right > 0 && bottom > 0 && object->sprite) {
                ((short *)object->sprite)[0xc] = left;
                ((short *)object->sprite)[0xd] = top;
                ((short *)object->sprite)[0xe] = right;
                ((short *)object->sprite)[0xf] = bottom;
            }
        }
        if (object->sprite && object->spriteKind == 1) {
            if (object->x != -1 && object->y != -1) {
                if (object->walkType == 1 && !g_vmstate->flag0) {
                    int scale;

                    if (awaycurs_depth_scale_at(2, object->x, object->y, &object->region, &scale)) {
                        sprite_set_scale(object->sprite, scale);
                    }
                } else {
                    sprite_set_scale(object->sprite, 0x100);
                }
                sprite_place(object->sprite, object->x, object->y, object->region);
            }
            if (!(object->flags.packed & 0xa0)) {
                sprite_hide(object->sprite);
            } else {
                newwins_sprite_show(object->sprite);
            }
            if (object->anim != -1) {
                if (object->anim >= 0) {
                    sprite_set_animation(object->sprite, object->anim);
                } else {
                    sprite_hide(object->sprite);
                }
            } else {
                sprite_set_animation(object->sprite, 0);
            }
            bridge_sprite_set_object(object->sprite, object);
            if (object->layer == -1) {
                newwins_set_layer(object->sprite, -object->y);
            } else {
                newwins_set_layer(object->sprite, -object->layer);
            }
        } else if (object->sprite == 0 && object->id > 0x10) {
            if (object->x != -1 && object->width != -1) {
                int left = object->x - (object->width >> 1);
                int right = left + object->width;
                int top = object->y - object->height;
                int bottom = object->y;
                GameWindow *window = new ("..\\newobj\\object.cpp", 0x26b) GameWindow(&g_main_window, left, top, right, bottom, 0);

                object->sprite = (Sprite *)window;
                object->spriteKind = 0;
                if (object->layer == -1) {
                    newwins_set_layer((NewwinsWindow *)window, -object->y);
                } else {
                    newwins_set_layer((NewwinsWindow *)window, -object->layer);
                }
                if (!(object->flags.packed & 0xa0)) {
                    window->flags_15 |= 2;
                }
            }
        }
    }
    if (!(object->flags.packed & 0x20) || object_test_flag(object, 0x40) || object->screen != g_vmstate->screen) {
        if (object->sprite) {
            if (object->spriteKind == 1) {
                delete object->sprite;
            } else if (object->spriteKind == 0) {
                delete (GameWindow *)object->sprite;
            }
            object->spriteKind = -1;
            object->sprite = 0;
        }
        if (!object_test_flag(object, 0x40)) {
            if (lists_find_node(g_vmstate->lists[L_INVENTORY], object)) {
                g_vmstate->lists[L_INVENTORY] = lists_remove(g_vmstate->lists[L_INVENTORY], object);
            }
        }
    }
    if (object->voiceGroup == 0x5f) {
        if (object->flags.packed & 0x20) {
            if (object->id != 0x5f0100) {
                if (!lists_find_node(g_vmstate->lists[L_SHIP_VOICED], object)) {
                    g_vmstate->lists[L_SHIP_VOICED] = lists_append(g_vmstate->lists[L_SHIP_VOICED], object);
                }
            }
        }
    }
    if ((object->flags.packed & 0x20) && object->screen == g_vmstate->screen) {
        if (object->width != -1 && object->height != -1 && object->id > 0x10) {
            if (!lists_find_node(g_vmstate->lists[L_ON_SCREEN], object)) {
                g_vmstate->lists[L_ON_SCREEN] = lists_append(g_vmstate->lists[L_ON_SCREEN], object);
            }
        }
        if (!object->walkType && object->spriteId != -1) {
            if (!lists_find_node(g_vmstate->lists[L_SPRITES], object)) {
                g_vmstate->lists[L_SPRITES] = lists_append(g_vmstate->lists[L_SPRITES], object);
            }
        }
        if (object->id > 0x10 && object->walkType == 1) {
            if (!lists_find_node(g_vmstate->lists[L_SCALED], object)) {
                g_vmstate->lists[L_SCALED] = lists_append(g_vmstate->lists[L_SCALED], object);
            }
        }
    } else {
        if (lists_find_node(g_vmstate->lists[L_ON_SCREEN], object)) {
            g_vmstate->lists[L_ON_SCREEN] = lists_remove(g_vmstate->lists[L_ON_SCREEN], object);
        }
        if (lists_find_node(g_vmstate->lists[L_SCALED], object)) {
            g_vmstate->lists[L_SCALED] = lists_remove(g_vmstate->lists[L_SCALED], object);
        }
    }
    if (object->timer != -1) {
        if (IS_SET(object->flags.packed, 0x20) && object->screen == g_vmstate->screen) {
            if (object->timer) {
                object->timerDeadline = g_game_clock + object->timer * 0x123;
                if (!lists_find_node(g_vmstate->lists[L_TIMED], object)) {
                    g_vmstate->lists[L_TIMED] = lists_push_front(g_vmstate->lists[L_TIMED], object);
                }
            }
        } else {
            if (lists_find_node(g_vmstate->lists[L_TIMED], object)) {
                g_vmstate->lists[L_TIMED] = lists_remove(g_vmstate->lists[L_TIMED], object);
            }
        }
    }
}

/** @brief Does nothing.
 *  @note [asm] DOS 0xa89cc. Never called in the DOS build. */
void object_nothing()
{
}

/** @brief Allocates a blank object with `id`; 0 (and an error trace) if that id is already loaded.
 *  @note [asm] DOS 0xa89dd. Never called in the DOS build.  The memset's value and length are swapped in the original
 *  (0xa8a42: `memset(object, 0x108, 0)`), so it clears nothing. */
Object *object_create(int id)
{
    Object *object;

    if (object_find_loaded(id)) {
        trace("ERROR: %s\nFILE: %s\nLINE: %d\n", "Tried to create an object with an ID which is already in use.",
              "..\\newobj\\object.cpp", 0x2e8);
        return 0;
    }
    object = (Object *)mem_alloc(sizeof(Object), "OBJECT", "..\\newobj\\object.cpp", 0x2ec);
    memset(object, sizeof(Object), 0);
    object->signature = 0x424f214a;
    object->id = id;
    return object;
}

/** @brief Flushes pending changes from loaded objects into the diff chain.
 *  @note [dec] DOS 0xa8a7a, Mac 0x167cd8. Both visit the loaded-object
 *  list in order and record objects whose dirty flags are nonzero. */
void object_save_all_diffs()
{
    Object *object;
    LoadedObjectNode *node;

    if (g_loaded_objects != 0) {
        for (node = (LoadedObjectNode *)g_loaded_objects; node != 0; node = node->next) {
            object = node->object;
            if (object->dirty != 0) {
                trace("Saving diff for object %lx\n", object->id);
                object->record_diffs();
            }
        }
    }
}

/** @brief Removes an object from every list it is in and frees it: records its diffs first, drops it from the crew/inventory/timer
 *  lists, frees its entry lists, phaser data and sprite, then the object itself.
 *  @details Does nothing (the object stays loaded) when it is in the player's inventory, the ship inventory or the stunned list.
 *  @note DOS VA 0xa8ae4 (1244 bytes), Mac 0x167d5c.  Both builds run the same steps in the same order.  Differences: debug traces
 *  ("Saving diff for object %lx", "Saving phaser diff for object %lx" on DOS only), the global addresses, and the Mac decompile having
 *  dropped the arguments of the two sprite-destroy calls (compiler inlining).
 *  @note [asm] The stunned list is tested again after the early return for it, and that removal can never run. */
void Object::unload()
{
    if (this->sprite != 0 && this->spriteKind == 1) {
        object_queue_op(this, 2);
    }
    if (lists_find_node(g_vmstate->lists[L_INVENTORY], this) || lists_find_node(g_vmstate->lists[L_SHIP_INVENTORY], this)) {
        return;
    }
    if (lists_find_node(g_vmstate->lists[L_STUNNED], this)) {
        return;
    }
    if (this->dirty != 0) {
        trace("Saving diff for object %lx\n", this->id);
        record_diffs();
    }
    if (this->phaser != 0) {
        if (this->phaser->dirty != 0) {
            trace("Saving phaser diff for object %lx\n", this->id);
            record_diffs();
        }
    }
    g_loaded_objects = lists_remove(g_loaded_objects, this);
    if (lists_find_node(g_vmstate->lists[L_ON_SCREEN], this)) {
        g_vmstate->lists[L_ON_SCREEN] = lists_remove(g_vmstate->lists[L_ON_SCREEN], this);
    }
    if (lists_find_node(g_vmstate->lists[L_SHIP_VOICED], this)) {
        g_vmstate->lists[L_SHIP_VOICED] = lists_remove(g_vmstate->lists[L_SHIP_VOICED], this);
    }
    if (lists_find_node(g_vmstate->lists[L_UNUSED_98], this)) {
        g_vmstate->lists[L_UNUSED_98] = lists_remove(g_vmstate->lists[L_UNUSED_98], this);
    }
    if (lists_find_node(g_vmstate->lists[L_SPRITES], this)) {
        g_vmstate->lists[L_SPRITES] = lists_remove(g_vmstate->lists[L_SPRITES], this);
    }
    if (lists_find_node(g_vmstate->lists[L_SCALED], this)) {
        g_vmstate->lists[L_SCALED] = lists_remove(g_vmstate->lists[L_SCALED], this);
    }
    if (lists_find_node(g_vmstate->lists[L_ORIGINAL_TEAM], this)) {
        g_vmstate->lists[L_ORIGINAL_TEAM] = lists_remove(g_vmstate->lists[L_ORIGINAL_TEAM], this);
    }
    if (lists_find_node(g_vmstate->lists[L_STUNNED], this)) {
        g_vmstate->lists[L_STUNNED] = lists_remove(g_vmstate->lists[L_STUNNED], this);
    }
    if (lists_find_node(g_vmstate->lists[L_UNUSED_AC], this)) {
        g_vmstate->lists[L_UNUSED_AC] = lists_remove(g_vmstate->lists[L_UNUSED_AC], this);
    }
    if (this->descriptions != 0) {
        lists_free(this->descriptions, (ListRelease)mem_free);
    }
    if (this->phaser != 0) {
        if (this->phaser->entries[0] != 0) {
            result_free_entry_list(this->phaser->entries[0]);
        }
        if (this->phaser->entries[1] != 0) {
            result_free_entry_list(this->phaser->entries[1]);
        }
        if (this->phaser->entries[2] != 0) {
            result_free_entry_list(this->phaser->entries[2]);
        }
        mem_free(this->phaser, "..\\newobj\\object.cpp", 0x364);
    }
    if (this->sprite != 0) {
        if (this->spriteKind == 0) {
            delete (GameWindow *)this->sprite;
        } else if (this->spriteKind == 1) {
            delete (Sprite *)this->sprite;
        }
        this->sprite = 0;
        this->spriteKind = -1;
    }
    if (lists_find_node(g_vmstate->lists[L_TIMED], this)) {
        g_vmstate->lists[L_TIMED] = lists_remove(g_vmstate->lists[L_TIMED], this);
    }
    result_free_entry_list(this->entries[ENT_USE]);
    result_free_entry_list(this->entries[ENT_GET]);
    result_free_entry_list(this->entries[ENT_LOOK]);
    result_free_entry_list(this->entries[ENT_TIMER]);
    mem_free(this, "..\\newobj\\object.cpp", 0x37c);
}

/** @brief Unloads all currently loaded objects, then frees the list.
 *  @note [dec] DOS 0xa8fc0, Mac 0x1681b4. Both fetch the next node
 *  before unloading the current object. */
void object_unload_all()
{
    LoadedObjectNode *node;

    if (g_loaded_objects != 0) {
        node = (LoadedObjectNode *)g_loaded_objects;
        while (node != 0) {
            Object *object = node->object;
            node = node->next;
            object->unload();
        }
        lists_free(g_loaded_objects, 0);
        g_loaded_objects = 0;
    }
}

/** @brief Looks for an object ID in the list of loaded objects.
 *  @note [dec/asm] DOS 0xa9023, Mac 0x168224. Both traverse in list
 *  order and return the first match. */
Object *object_find_loaded(int id)
{
    Object *object = 0;
    LoadedObjectNode *node;

    if (g_loaded_objects == 0)
        return 0;
    for (node = (LoadedObjectNode *)g_loaded_objects; node != 0; node = node->next) {
        object = node->object;
        if (object->id == id)
            return object;
    }
    return 0;
}

/** @brief Finds an object by ID and loads it if needed.
 *  @note [dec/asm] DOS 0xa908e, Mac 0x168280. The ID constraints and
 *  lookup order agree. The Mac build drops the diagnostic traces. */
Object *object_find(int id)
{
    Object *object = 0;

    if ((id < 0 || id > 0x610000) || id == 0x10) {
        trace("ObjectFind(%lx) incorrect?\n", id);
        return 0;
    }
    object = object_find_loaded(id);
    if (object != 0)
        return object;
    object = object_load(id);
    if (object != 0) {
        trace("ObjectFind(%lx) required file i/o\n", object->id);
        return object;
    }
    trace("ObjectFind(%lx) ERROR: Object id incorrect!\n", id);
    return 0;
}

/** @brief Tests whether any loaded object has one of the `mask` bits in Object::flags.
 *  @note [asm] DOS 0xa9143. Never called in the DOS build. */
bool object_any_has_flags(dword mask)
{
    Object *object;
    ListNode *node;

    if (g_loaded_objects == 0) {
        return 0;
    }
    for (node = (ListNode *)g_loaded_objects; node; node = node->next) {
        object = (Object *)node->data;
        if (object->flags.packed & mask) {
            return 1;
        }
    }
    return 0;
}

/** @brief Shows a message in the mono-monitor debug window and, if `wait`, waits for a key.
 *  @note [asm] DOS 0xa91a0. Never called in the DOS build. */
void object_debug_message(char *text, char wait)
{
    if (g_mono_window) {
        mono_window_from_template(g_text_object_struct, text);
    } else {
        return;
    }
    if (wait) {
        mono_menu_modal_loop();
    }
}

/** @brief Finds the action square (an object of the action-square list) of a region; 0 if none.
 *  @note [asm] DOS 0xa91db. */
Object *object_find_action_square(int region)
{
    ListNode *node;
    Object *object;

    for (node = (ListNode *)g_vmstate->lists[L_ACTION_SQUARES]; node; node = node->next) {
        object = (Object *)node->data;
        if (region == object->region) {
            return object;
        }
    }
    return 0;
}

/** @brief End-of-walk callback of every walker: stands the sprite, finds the region it stopped in, performs that region's action
 *  square (with the walker as the actor), and records the new position.
 *  @note [asm] DOS 0xa9237. Installed as a callback (DOS 0x3c021, 0xa9fc5, 0xaa169). */
void object_walk_done(void *walker)
{
    Object *object;
    Object *square;

    object = (Object *)walker;
    sprite_set_animation(object->sprite, 0x4e);
    awaycurs_depth_scale_at(2, object->x, object->y, &object->region, 0);
    square = object_find_action_square(object->region);
    if (square) {
        object_queue_op(object, 2);
        object_perform_action(square, 0, object->id, -1, -1, -1);
    }
    object_queue_op(object, 0);
    object->dirty |= OBJ_DIRTY_CORE;
    object->record_diffs();
}

/** @brief Performs a user action on an object (the script VM's event entry point): 0 USE, 1 GET, 2 LOOK, 3 TIMER, 4 WALK,
 *  5 TALK and 6 TALK without walking over first.  Runs the object's entry list for the action with a fresh CTX, and handles the
 *  built-in cases: the phaser (USE of 0x7003), stun/kill settings and the medical kits (USE of 0x7000/0x7001/0x7004), a LOOK
 *  or WALK through a transition object, and the walk to a speaker before TALK.  The outermost call shows the busy cursor and, when
 *  the world state asks for it, reloads the screen afterwards.
 *  @return the RESULT_* bits of what ran (0x4000: no talk string; 0x80000: the phaser could not fire).
 *  @note [asm] DOS 0xa92ee. */
unsigned object_perform_action(Object *object, char action, int who, unsigned other, unsigned x, int y)
{
    unsigned status;
    Object *talker;
    int saved;
    CTX ctx;
    CTX *context;
    char text[40];
    dword transition;
    WalkPoint to;
    ListNode *node;

    status = 0;
    talker = 0;
    if (action < 0 || action > 6) {
        trace("Unknown event type %d\n");
        return 0;
    }
    saved = g_action_depth;
    if (g_action_depth == 0) {
        awaycurs_idle_cursor_timer(1);
        g_action_who = who;
        g_action_object = object;
        g_action_depth = 1;
    }
    trace("Executing( %x, %d, %x, %x, %d, %d )\n", object != 0 ? object->id : -1, (int)action, (int)who, (int)other, x,
          y);
    ctx.my = object;
    ctx.action = action;
    ctx.other = other;
    ctx.who = who;
    ctx.x = x;
    ctx.y = y;
    if (who != -1) {
        talker = object_find_loaded(who);
    }
    context = &ctx;
    TRACE_CTX(context);
    switch (action) {
    case ENT_USE:
        trace("%s USE %d\n", object->name, other);
        switch (other) {
        case OBJECT_PHASER: {
            Object *shooter;
            Object *target;

            shooter = object_find(ctx.who);
            target = object_find(other);
            if (!(target->flags.packed & 0x40)) {
                break;
            }
            if (object && object->phaser && object->id > 0x10 && shooter->phaser->health > 0
                && shooter->phaser->health > shooter->phaser->stun_health) {
                status = result_run_entries(&ctx, object->entries[action]);
                if (status & 0x804) {
                    break;
                }
                object_fire_phaser(shooter, ctx.my);
                if (object->phaser->gtp_max_setting != -1 && object->phaser->gtp_max_setting >= g_vmstate->phaserSetting) {
                    if (object->phaser->entries[1]) {
                        status = result_run_entries(&ctx, object->phaser->entries[1]);
                    }
                }
                if (object->phaser->damage_min_setting <= g_vmstate->phaserSetting) {
                    object->phaser->dirty = 4;
                    object->phaser->health -= g_vmstate->phaserSetting - object->phaser->damage_min_setting + 1;
                    trace("Phaser result context:\n     ");
                    TRACE_CTX(context);
                    if (object->phaser->gtp_min_setting <= g_vmstate->phaserSetting && object->phaser->gtp_max_setting == -1) {
                        if (object->phaser->entries[1]) {
                            status = result_run_entries(&ctx, object->phaser->entries[1]);
                        }
                    }
                    if (object->phaser->health < 0) {
                        if (object->phaser->entries[2]) {
                            status = result_run_entries(&ctx, object->phaser->entries[2]);
                        }
                    } else if (object->phaser->health <= object->phaser->stun_health && !object->phaser->stunned) {
                        if (object->phaser->entries[0]) {
                            status = result_run_entries(&ctx, object->phaser->entries[0]);
                        }
                        object->phaser->stunned = 1;
                        object->phaser->deadline_20 = object->phaser->deadline_1c = g_game_clock;
                    }
                }
                status &= ~2;
                status |= 0x8000;
                object->diff_record_phaser();
            } else {
                status = 0x80000;
            }
            break;
        }
        case OBJECT_MEDICAL_TRICORDER:
        case OBJECT_TRICORDER:
        case OBJECT_MEDICAL_KIT: {
            Object *target;

            target = object_find(other);
            if (!(target->flags.packed & 0x40)) {
                break;
            }
            if (ctx.my && ctx.my->id < 0x10 && other != OBJECT_TRICORDER) {
                if (ctx.my->phaser->health == ctx.my->phaser->max_health) {
                    if (other == OBJECT_MEDICAL_KIT) {
                        strcpy(text, "@95,34,2");
                    } else {
                        sprintf(text, "@95,34,%d", ctx.my->id + 6);
                    }
                } else if (ctx.my->phaser->health >= ctx.my->phaser->stun_health) {
                    if (other == OBJECT_MEDICAL_KIT) {
                        strcpy(text, "@95,34,2");
                    } else {
                        sprintf(text, "@95,34,%d", ctx.my->id + 0xf);
                    }
                } else if (ctx.my->phaser->health >= 0) {
                    if (other == OBJECT_MEDICAL_KIT) {
                        sprintf(text, "@95,34,%d", ctx.my->id + 0xf);
                    } else {
                        sprintf(text, "@95,34,%d", ctx.my->id + 0x18);
                    }
                    if (other == OBJECT_MEDICAL_KIT) {
                        if (ctx.who == 5) {
                            ctx.my->phaser->health = ctx.my->phaser->stun_health + 4;
                        } else {
                            ctx.my->phaser->health = ctx.my->phaser->stun_health;
                        }
                        if (ctx.my->phaser->health > ctx.my->phaser->stun_health) {
                            result_move_object(ctx.my, 1);
                        }
                        ctx.my->diff_record_phaser();
                    }
                } else {
                    if (other == OBJECT_MEDICAL_KIT) {
                        sprintf(text, "@95,34,%d", ctx.my->id + 0xf);
                    } else {
                        sprintf(text, "@95,34,%d", ctx.my->id + 0x21);
                    }
                    if (other == OBJECT_MEDICAL_KIT) {
                        if (ctx.who == 5) {
                            ctx.my->phaser->health = ctx.my->phaser->stun_health + 2;
                        } else {
                            ctx.my->phaser->health = ctx.my->phaser->stun_health;
                        }
                        if (ctx.my->phaser->health > ctx.my->phaser->stun_health) {
                            result_move_object(ctx.my, 1);
                        }
                        ctx.my->diff_record_phaser();
                    }
                }
                if (ctx.my->id == ctx.who && other == OBJECT_MEDICAL_TRICORDER) {
                    strcpy(text, "@95,34,4");
                }
                if (text[0]) {
                    talk_dispatch_line(ctx.my->id >> 16, ctx.my, ctx.who, text, -1, -1, -1);
                }
                status = 0x8000;
                break;
            }
        }
        default:
            if (object) {
                if (!IN_SCRIPT_WORLD(object->id)) {
                    break;
                }
                status = result_run_entries(&ctx, object->entries[action]);
                transition = object->transition;
                if (((status & 0x2000) == 0 ? 1 : 0) && other != -1 && other != object->id) {
                    ctx.my = object_find(other);
                    if (ctx.my == 0) {
                        trace("Cannot find target object %x", other);
                    } else {
                        if (ctx.my->transition != -1) {
                            transition = ctx.my->transition;
                        }
                        ctx.other = object->id;
                        object = ctx.my;
                        if (!IN_SCRIPT_WORLD(object->id)) {
                            break;
                        }
                        status |= result_run_entries(&ctx, object->entries[action]);
                    }
                }
            }
            break;
        }
        break;
    case ENT_GET:
        trace("%s GET %d\n", object->name, other);
        if (object) {
            status = result_run_entries(&ctx, object->entries[action]);
        }
        break;
    case ENT_LOOK:
        trace("%s LOOK %d\n", object->name, other);
        if (object->id == OBJECT_TRICORDER) {
            status = 1;
        }
        if (object) {
            if (object->entries[action]) {
                if (!IN_SCRIPT_WORLD(object->id)) {
                    break;
                }
                status = result_run_entries(&ctx, object->entries[action]);
                if (object->transition != -1) {
                    Object *target;

                    target = 0;
                    target = object_find(object->transition);
                    if (target == 0) {
                        trace("Cannot find transition object %x in %x!\n", target, object->id);
                        object_fatal("aborting...\n", 0x5b4);
                    }
                    to.x = target->x;
                    to.y = target->y;
                    ctx.my = target;
                    ctx.action = 0;
                    ctx.other = -1;
                    ctx.x = to.x;
                    ctx.y = to.y;
                    object_queue_delayed(&ctx, 0);
                }
            } else {
                object_talk_fallback(who, object);
                status = 0;
            }
        }
        break;
    case 4: {
        Object *walker;

        trace("%s WALK %d\n", object->name, other);
        walker = object_find(who);
        if (walker) {
            if (object) {
                if (object->transition != -1) {
                    Object *target;

                    target = 0;
                    target = object_find(object->transition);
                    if (target == 0) {
                        trace("Cannot find transition object %x in %x!\n", target, object->id);
                        object_fatal("aborting...\n", 0x5e1);
                    }
                    to.x = target->x;
                    to.y = target->y;
                    ctx.my = target;
                    ctx.action = 0;
                    ctx.other = -1;
                    ctx.x = to.x;
                    ctx.y = to.y;
                    object_queue_delayed(&ctx, 0);
                } else {
                    to.x = object->x;
                    to.y = object->y;
                }
            } else {
                to.x = x;
                to.y = y;
            }
            walker->dirty |= 1;
            if (!awayteam_walk_to(walker, &to, object_walk_done)) {
                if (to.x != walker->x || to.y != walker->y) {
                    status |= 4;
                } else {
                    object_queue_op(walker, 0);
                }
            } else {
                ctx.my = walker;
                ctx.action = 4;
                ctx.other = -1;
                ctx.x = to.x;
                ctx.y = to.y;
                object_queue_delayed(&ctx, 0);
            }
        }
        break;
    }
    case 5:
    case 6:
        trace("%s TALK %d\n", object->name, other);
        if (!strlen(object->talk)) {
            trace("Talk string empty for object %lx\n", object->id);
            status = 0x4000;
            break;
        }
        if (talker) {
            if (g_vmstate->world < 0x10 && action != 6
                && !result_within_distance(0xb4, object->x, object->y, talker->x, talker->y)) {
                ctx.action = 6;
                object_queue_delayed(&ctx, 0);
                talker->dirty |= 1;
                to.x = object->x + (ctx.my->x > talker->x ? -object->width : object->width);
                to.y = object->y + 2;
                if (!awayteam_walk_to(talker, &to, object_walk_done)) {
                    if (to.x != talker->x || to.y != talker->y) {
                        status |= 4;
                    } else {
                        object_queue_op(talker, 0);
                    }
                } else {
                    ctx.my = talker;
                    ctx.action = 4;
                    ctx.other = -1;
                    ctx.x = to.x;
                    ctx.y = to.y;
                    object_queue_delayed(&ctx, 0);
                }
            } else if (object) {
                if (object->talk[0]) {
                    talk_dispatch_line(object->id >> 16, object,
                                object->talk[0] == '@' || object->talk[0] == '!' ? ctx.who : object->id, object->talk,
                                object->voiceGroup, object->voiceSubgroup, object->voiceId);
                }
            }
        } else if (object) {
            talk_dispatch_line(object->id >> 16, object, g_vmstate->selectedId, object->talk, object->voiceGroup, object->voiceSubgroup, object->voiceId);
        }
        break;
    case ENT_TIMER:
        trace("%s TIMER %d\n", object->name, other);
        if (object) {
            status = result_run_entries(&ctx, object->entries[action]);
        }
        break;
    default:
        trace("Unknown user action %d\n", action);
        break;
    }
    if (saved == 0) {
        if (g_vmstate->flag0) {
            Object *member;

            for (node = (ListNode *)g_vmstate->awayTeam; node; node = node->next) {
                member = (Object *)node->data;
                member->region = -1;
            }
            for (node = (ListNode *)g_vmstate->lists[L_STUNNED]; node; node = node->next) {
                member = (Object *)node->data;
                member->region = -1;
            }
            load_screen(g_vmstate->screen, 0);
            if (g_vmstate->world != 0 && g_vmstate->world != 0x5f) {
                away_ui_build();
            }
        }
        awaycurs_idle_cursor_timer(0);
    }
    g_action_depth = saved;
    if (g_action_depth == 0) {
        g_action_object = 0;
    }
    if (status) {
        trace("FAIL STRING: %s, value 0x%x.\n", lib3d_stock_fail_line(action, who, status), status);
    }
    return status;
}

/** @brief Tests whether object operations are waiting.
 *  @note [asm] DOS 0xaa490. */
char object_queue_nonempty()
{
    return g_action_queue != 0;
}

/** @brief Runs or drops queued actions (QueueOp).  A delayed action that returns bit 4 drops the other delayed actions of the
 *  same actor.
 *  @note [asm] DOS 0xaa4bf. QUEUE_RUN_DELAYED sets and at once restores the selected crew member, so the actor is never
 *  selected while its action runs (QUEUE_RUN does it correctly). */
void object_queue_op(Object *object, int op)
{
    CTX *entry;
    ListNode *node;
    int who;
    int saved;

    entry = 0;
    switch (op) {
    case QUEUE_RUN_DELAYED:
        if (g_delayed_actions == 0) {
            break;
        }
        node = (ListNode *)g_delayed_actions;
        while (node) {
            for (; node; node = node->next) {
                entry = (CTX *)node->data;
                if (entry->who == object->id) {
                    break;
                }
            }
            if (node == 0) {
                return;
            }
            node = node->next;
            g_delayed_actions = lists_remove(g_delayed_actions, entry);
            trace("[QUEUE] ");
            if (entry->who >= 0x10) {
                who = g_vmstate->selectedId;
            } else {
                who = entry->who;
            }
            saved = g_vmstate->selectedId;
            g_vmstate->selectedId = who;
            g_vmstate->selectedId = saved;
            if (entry->action != 4) {
                CTX *other;
                unsigned result;

                result = object_perform_action(entry->my, entry->action, entry->who, entry->other, entry->x, entry->y);
                if (IS_SET(result, 4)) {
                    node = (ListNode *)g_delayed_actions;
                    while (node) {
                        other = (CTX *)node->data;
                        if (other->who == entry->who) {
                            node = node->next;
                            g_delayed_actions = lists_remove(g_delayed_actions, other);
                            mem_free(other, "..\\newobj\\object.cpp", 0x6e5);
                        } else {
                            node = node->next;
                        }
                    }
                } else if (node != 0 && lists_find_node(g_delayed_actions, node->data) == 0) {
                    node = (ListNode *)g_delayed_actions;
                }
            }
            mem_free(entry, "..\\newobj\\object.cpp", 0x6f1);
        }
        break;
    case QUEUE_FLUSH:
        if (g_delayed_actions == 0) {
            break;
        }
        if (object->sprite && object->spriteKind == 1) {
            sprite_free_path(object->sprite);
            if (object->id < 0x10 && object->state != 3 && object->state != 2) {
                sprite_set_animation(object->sprite, 0x4e);
            }
        }
        for (;;) {
            for (node = (ListNode *)g_delayed_actions; node; node = node->next) {
                entry = (CTX *)node->data;
                if (entry->who == object->id) {
                    break;
                }
            }
            if (node == 0) {
                return;
            }
            trace("[QUEUE FLUSH] ");
            g_delayed_actions = lists_remove(g_delayed_actions, entry);
            mem_free(entry, "..\\newobj\\object.cpp", 0x713);
        }
    case QUEUE_RUN:
        while (g_action_queue) {
            entry = (CTX *)((ListNode *)g_action_queue)->data;
            trace("[QUEUE] ");
            if (entry->who >= 0x10) {
                who = g_vmstate->selectedId;
            } else {
                who = entry->who;
            }
            saved = g_vmstate->selectedId;
            g_vmstate->selectedId = who;
            object_perform_action(entry->my, entry->action, entry->who, entry->other, entry->x, entry->y);
            g_vmstate->selectedId = saved;
            g_action_queue = lists_remove(g_action_queue, entry);
            mem_free(entry, "..\\newobj\\object.cpp", 0x72b);
        }
        break;
    case QUEUE_CLEAR:
        trace("[QUEUE CLEARED] ");
        if (g_delayed_actions) {
            lists_free(g_delayed_actions, (ListRelease)mem_free);
            g_delayed_actions = 0;
        }
        if (g_action_queue) {
            lists_free(g_action_queue, (ListRelease)mem_free);
            g_action_queue = 0;
        }
        break;
    }
}

/** @brief Queues a copy of an action context: queue 0 is the delayed-action list (an action already waiting for the same object,
 *  action and actor is overwritten instead), queue 1 the object queue.  An actor of 0x10 means the selected crew member.
 *  @note [asm] DOS 0xaa8fa. */
void object_queue_delayed(CTX *ctx, int queue)
{
    ListNode *node;
    CTX *entry;
    int reuse;

    entry = 0;
    reuse = 1;
    if (queue == 0 && g_delayed_actions) {
        for (node = (ListNode *)g_delayed_actions; node; node = node->next) {
            entry = (CTX *)node->data;
            if (entry->my == ctx->my && entry->action == ctx->action && entry->who == ctx->who) {
                break;
            }
            entry = 0;
        }
    }
    if (ctx->who == 0x10) {
        ctx->who = g_vmstate->selectedId;
    }
    trace("Delay( %x, %d, %x, %x, %d, %d )\n", ctx->my->id, ctx->action, ctx->who, ctx->other, ctx->x, ctx->y);
    if (entry == 0) {
        entry = (CTX *)mem_alloc(sizeof(CTX), "CTX", "..\\newobj\\object.cpp", 0x75c);
        reuse = 0;
    }
    if (entry == 0) {
        object_fatal("Out of memory.\n", 0x761);
    }
    memcpy(entry, ctx, sizeof(CTX));
    if (reuse == 0) {
        if (queue == 0) {
            g_delayed_actions = lists_push_front(g_delayed_actions, entry);
        } else if (queue == 1) {
            g_action_queue = lists_push_front(g_action_queue, entry);
        }
    }
}

/** @brief Allocates the world state block, sets every id, screen and startup field to "none" (-1) and every list to empty, then
 *  loads the crew and the ship's inventory.
 *  @note [asm] DOS 0xaaa9c. lists[L_INVENTORY] is cleared twice; lists[L_SHIP_VOICED] and lists[L_UNUSED_98] are not cleared. */
void vmstate_create()
{
    g_vmstate = (WorldObj *)mem_alloc(sizeof(WorldObj), "WorldObj", "..\\newobj\\object.cpp", 0x772);
    if (g_vmstate == 0) {
        object_fatal("malloc failed\n", 0x775);
    }
    g_vmstate->unused_bc = 0;
    g_vmstate->unused_c0 = -1;
    g_vmstate->unused_c4 = -1;
    g_vmstate->unused_c8[0] = -1;
    g_vmstate->unused_c8[1] = -1;
    g_vmstate->unused_60 = -1;
    g_vmstate->unused_64 = -1;
    g_vmstate->unused_68[0] = -1;
    g_vmstate->unused_68[1] = -1;
    g_vmstate->unused_68[2] = -1;
    g_vmstate->unused_1c = -1;
    g_vmstate->flag0 = 0;
    g_vmstate->teamLeadId = -1;
    g_vmstate->teamLead = 0;
    g_vmstate->selectedId = -1;
    g_vmstate->selected = 0;
    g_vmstate->screen = -1;
    g_vmstate->world = -1;
    g_vmstate->nextEntrance = -1;
    g_vmstate->entrance = -1;
    g_vmstate->beamScreen = -1;
    g_vmstate->beamWorld = -1;
    g_vmstate->beamEntrance = -1;
    g_vmstate->startup.screen = -1;
    g_vmstate->startup.target = -1;
    g_vmstate->startup.action = -1;
    g_vmstate->startup.actor = -1;
    g_vmstate->startup.other = -1;
    g_vmstate->startup.argument_14 = -1;
    g_vmstate->startup.argument_18 = -1;
    g_vmstate->startup.argument_1c = -1;
    g_vmstate->startup.argument_1e = -1;
    g_vmstate->startup.argument_20 = -1;
    g_vmstate->startup.argument_21 = -1;
    g_vmstate->startup.argument_22 = -1;
    g_vmstate->crewAboard = 0;
    g_vmstate->stunnedCrew = 0;
    g_vmstate->awayTeam = 0;
    g_vmstate->lists[L_INVENTORY] = 0;
    g_vmstate->lists[L_SHIP_INVENTORY] = 0;
    g_vmstate->lists[L_ACTION_SQUARES] = 0;
    g_vmstate->lists[L_ON_SCREEN] = 0;
    g_vmstate->lists[L_SPRITES] = 0;
    g_vmstate->lists[L_SCALED] = 0;
    g_vmstate->lists[L_ORIGINAL_TEAM] = 0;
    g_vmstate->lists[L_INVENTORY] = 0;
    g_vmstate->lists[L_TIMED] = 0;
    g_vmstate->lists[L_STUNNED] = 0;
    g_vmstate->lists[L_UNUSED_AC] = 0;
    g_vmstate->beamQueue = 0;
    g_vmstate->phaser_map = 0;
    g_vmstate->phaserSetting = 0;
    g_vmstate->screens = 0;
    g_vmstate->screenData = 0;
    g_vmstate->advice = 0;
    g_vmstate->adviceLength = 0;
    g_vmstate->regionList = 0;
    screen_load_crew_and_inventory();
}

/** @brief Frees the world state block and the lists it owns (not the objects in them).
 *  @note [asm] DOS 0xaadf9. */
void vmstate_free()
{
    if (g_vmstate) {
        if (g_vmstate->lists[L_ON_SCREEN]) {
            lists_free(g_vmstate->lists[L_ON_SCREEN], 0);
        }
        if (g_vmstate->lists[L_ACTION_SQUARES]) {
            lists_free(g_vmstate->lists[L_ACTION_SQUARES], 0);
        }
        if (g_vmstate->lists[L_SPRITES]) {
            lists_free(g_vmstate->lists[L_SPRITES], 0);
        }
        if (g_vmstate->lists[L_SCALED]) {
            lists_free(g_vmstate->lists[L_SCALED], 0);
        }
        if (g_vmstate->lists[L_ORIGINAL_TEAM]) {
            lists_free(g_vmstate->lists[L_ORIGINAL_TEAM], 0);
        }
        if (g_vmstate->lists[L_INVENTORY]) {
            lists_free(g_vmstate->lists[L_INVENTORY], 0);
        }
        if (g_vmstate->lists[L_TIMED]) {
            lists_free(g_vmstate->lists[L_TIMED], 0);
        }
        if (g_vmstate->lists[L_STUNNED]) {
            lists_free(g_vmstate->lists[L_STUNNED], 0);
        }
        if (g_vmstate->lists[L_UNUSED_AC]) {
            lists_free(g_vmstate->lists[L_UNUSED_AC], 0);
        }
        if (g_vmstate->beamQueue) {
            lists_free(g_vmstate->beamQueue, 0);
        }
        mem_free(g_vmstate, "..\\newobj\\object.cpp", 0x7e6);
    }
}

/** @brief Has `speaker` say the object's description line for them ("|" + text), or their stock line if there is none.
 *  @note [asm] DOS 0xaaf8e. */
void object_talk_fallback(int speaker, Object *object)
{
    char buffer[256];
    unsigned i;
    ListNode *node;
    ObjectDescription *description;
    SpeechRef *speech;
    char *text;

    text = 0;
    for (node = (ListNode *)object->descriptions; node; node = node->next) {
        description = (ObjectDescription *)node->data;
        for (i = 0; i < 15; i++) {
            if (description->speakers[i] == speaker && description->text[0]) {
                strcpy(buffer + 1, description->text);
                buffer[0] = '|';
                text = buffer;
                speech = &description->speech;
                break;
            }
        }
        if (text) {
            break;
        }
    }
    if (text == 0) {
        SpeechRef fallback;

        text = lib3d_stock_fail_line(2, speaker, 0);
        fallback.value4 = -1;
        fallback.value0 = -1;
        fallback.value8 = -1;
        speech = &fallback;
        g_replay_recording = 0;
        talk_dispatch_line(g_vmstate->world, 0, speaker, text, speech->value4, speech->value8, speech->value0);
        g_replay_recording = 1;
    } else {
        talk_dispatch_line(g_vmstate->world, 0, speaker, text, speech->value4, speech->value8, speech->value0);
    }
}

/** @brief Returns the id of the highest-ranking crew member in `team`, or else the first member's id; 0 for an empty team.
 *  @note [asm] DOS 0xab0f9. */
int object_first_crew(ListNode *team)
{
    unsigned i;
    ListNode *node;

    for (i = 0; i < 9; i++) {
        for (node = team; node; node = node->next) {
            if (((Object *)node->data)->id == g_crew_rank[i]) {
                return g_crew_rank[i];
            }
        }
    }
    if (team == 0 || team->data == 0) {
        return 0;
    }
    return ((Object *)team->data)->id;
}

/** @brief Tests an object's flags against `mask`.
 *  @note [asm] DOS 0xab186. */
char object_test_flag(Object *object, dword mask)
{
    return (object->flags.packed & mask) ? (char)1 : (char)0;
}

/** @brief Tests an object's flags against `mask` (the object must exist).
 *  @note [asm] DOS 0xab1b7. Never called in the DOS build. */
char object_has_flags(int id, dword mask)
{
    Object *object;

    object = object_find(id);
    return (object->flags.packed & mask) ? (char)1 : (char)0;
}

/** @brief Tests membership in the loaded phaser-object map.
 *  @note [dec] DOS 0xab1f7, Mac 0x16a1dc. The first word is a count
 *  followed by object IDs. Both return false if the map is absent. */
bool object_is_required(int id)
{
    dword index;
    if (g_vmstate->phaser_map == 0)
        return 0;
    for (index = 0; index < *(const dword *)g_vmstate->phaser_map; index++) {
        if (((const dword *)g_vmstate->phaser_map + 1)[index] == id)
            return 1;
    }
    return 0;
}

/** @brief Plays a crew member's hit animation (`effect` + 0x3c) at the sprite's origin, snapping it back if it is within 10
 *  pixels, and says the crew member's hurt line.
 *  @note [asm] DOS 0xab260. The first abs() call is compiled without pushing its argument (0xab29c), so it tests whatever is on
 *  the stack; this compiler does the same. */
void object_crew_hit_effect(Sprite *sprite, int crew, int effect)
{
    char name[20];
    SpriteAnim *anim;
    short *origin;

    origin = (short *)object_address_a8(sprite);
    sprite_free_path(sprite);
    if (abs(origin[0] - sprite_get_x(sprite)) < 10 && abs(origin[1] - sprite_get_y(sprite)) < 10) {
        sprite_place(sprite, origin[0], origin[1], 0);
    }
    anim = (SpriteAnim *)newwins_sprite_get_object(sprite);
    anim->x = origin[0];
    anim->y = origin[1];
    anim->frame = effect + 0x3c;
    sprite_set_animation(sprite, anim->frame);
    if (g_crew_hurt_voice[crew] >= 0) {
        sprintf(name, "fe%02x%04x.vac", crew, g_crew_hurt_voice[crew]);
        voice_play(name, 0);
    }
}

/** @brief Applies a phaser hit of `damage` to an object's phaser data and runs its reaction: the "destroyed" entries (health at
 *  or below 0), the "hit" entries the first time health falls to the threshold, otherwise nothing.  Crew members also play
 *  their hit animation.
 *  @note [asm] DOS 0xab389. A negative `effect` means 6. */
void object_phaser_hit(Object *object, int effect, char damage)
{
    CTX ctx;

    if (object == 0 || object->phaser == 0) {
        return;
    }
    ctx.my = object;
    ctx.action = 0;
    ctx.other = -1;
    ctx.who = -1;
    ctx.x = -1;
    ctx.y = -1;
    object->phaser->health -= damage;
    if (object->id < 0x10) {
        awayteam_current_person_set(0);
    }
    if (effect < 0) {
        effect = 6;
    }
    if (object->phaser->health <= 0) {
        if (object->phaser->health < 0) {
            object->phaser->health = -1;
            object->state = 3;
        } else {
            object->state = 2;
        }
        if (object->phaser->entries[2]) {
            result_run_entries(&ctx, object->phaser->entries[2]);
        }
        if (!object->phaser->stunned) {
            if (object->id < 0x10) {
                object_crew_hit_effect(object->sprite, object->id, effect);
            }
            object->phaser->deadline_20 = object->phaser->deadline_1c = g_game_clock;
        }
    } else if (object->phaser->health <= object->phaser->stun_health && !object->phaser->stunned) {
        if (object->phaser->entries[0]) {
            result_run_entries(&ctx, object->phaser->entries[0]);
        }
        object->state = 2;
        object->phaser->stunned = 1;
        object->phaser->deadline_20 = object->phaser->deadline_1c = g_game_clock;
        if (object->id < 0x10) {
            object_crew_hit_effect(object->sprite, object->id, effect);
        }
    } else {
        object->state = 1;
    }
    object->phaser->dirty |= 4;
    object->diff_record_phaser();
}

/** @brief A crew member (or another object) fires a phaser at `target`: turns the shooter towards the target, plays the draw
 *  animation and the phaser sound, draws the beam from the muzzle to the target's hot spot (or its centre) until it ends.
 *  @note [asm] DOS 0xab55e. */
void object_fire_phaser(Object *shooter, Object *target)
{
    short *hot;
    short *origin;
    int oy;
    int ox;
    int hy;
    int hx;
    int direction;
    int x;
    int y;
    void *sample;
    int frame;
    ScreenPoint muzzle;
    ScreenPoint from;
    ScreenPoint to;
    GameWindow *beam;
    int next;

    x = -1;
    if (target->sprite && target->spriteKind == 1) {
        hot = sprite_get_hot_spot(target->sprite);
        origin = (short *)object_sprite_70(target->sprite);
        if (hot[0] || hot[1]) {
            ox = SPRITE_SCALED(target->sprite, hot[0]);
            oy = SPRITE_SCALED(target->sprite, hot[1]);
            hx = SPRITE_SCALED(target->sprite, origin[0]);
            hy = SPRITE_SCALED(target->sprite, origin[1]);
            x = sprite_get_x(target->sprite) + ox - hx;
            y = sprite_get_y(target->sprite) + oy - hy;
        }
    }
    if (x == -1) {
        int half;

        half = target->height ? target->height / 2 : (target->sprite ? sprite_get_height(target->sprite) / 2 : 0);
        x = target->x;
        y = target->y - half;
    }
    if (shooter->id < 0x10) {
        if (awayteam_sprite_has_path(shooter->sprite)) {
            sprite_free_path(shooter->sprite);
        }
        if (y > shooter->y) {
            if (shooter->x - shooter->width / 2 > x) {
                direction = 7;
            } else if (shooter->width / 2 + shooter->x > x) {
                direction = 6;
            } else {
                direction = 5;
            }
        } else if (shooter->y - shooter->height / 2 > y) {
            if (shooter->x - shooter->width / 2 > x) {
                direction = 10;
            } else if (shooter->width / 2 + shooter->x > x) {
                direction = 0;
            } else {
                direction = 2;
            }
        } else if (shooter->x - shooter->width / 2 > x) {
            direction = 9;
        } else if (shooter->width / 2 + shooter->x > x) {
            direction = 6;
        } else {
            direction = 5;
        }
        if (shooter->sprite && shooter->spriteKind == 1) {
            bridge_sprite_clear_field(shooter->sprite);
            sprite_set_animation(shooter->sprite, direction + 0xc);
        } else {
            trace("User of phaser does not have correct sprite.\n");
            return;
        }
    }
    tricord_phaser_origin(shooter->sprite, shooter, &muzzle, &frame, direction);
    if (shooter->id < 0x10) {
        while (transprm_sprite_frame(shooter->sprite) <= frame && !(sprite_get_flags(shooter->sprite) & 4)) {
            newwins_run_window_events(&g_main_window, RUN_ONCE_RESTING);
            screen_update_frame();
        }
        sample = sound_open_stream(0, "hphaser.rac", 0, 0, g_sound_volume);
    } else {
        sample = sound_open_stream(0, "c_phaser.mac", 0, 0, g_sound_volume);
    }
    tricord_phaser_origin(shooter->sprite, shooter, &muzzle, &frame, direction);
    from.set_x(x);
    from.set_y(y);
    to.set_x(muzzle.get_x());
    to.set_y(muzzle.get_y());
    phasanim_start_beam(g_phaser_beam, &from, &to);
    beam = phasanim_open_beam_window(&from, &to);
    if (target->sprite) {
        newwins_set_layer((NewwinsWindow *)beam, newwins_get_layer(target->sprite) - 10);
    } else {
        newwins_set_layer((NewwinsWindow *)beam, newwins_get_layer(shooter->sprite) - 10);
    }
    if (shooter->id < 0x10) {
        awayteam_sprite_pause_walk(shooter->sprite);
    }
    next = g_game_clock;
    while (object_byte_1a(g_phaser_beam)) {
        if (next + 6 <= (int)g_game_clock) {
            next += 6;
            beam->flags |= 8;
            newwins_run_window_events(&g_main_window, RUN_ONCE_RESTING);
            screen_update_frame();
            phasanim_draw_beam((PhaserBeam *)g_phaser_beam, 0);
        }
    }
    delete beam;
    if (sample) {
        while (sound_is_playing(sample)) {
            newwins_run_window_events(&g_main_window, RUN_ONCE_RESTING);
            screen_update_frame();
        }
        sound_free_sample(sample);
    }
    if (shooter->id < 0x10) {
        awayteam_sprite_stop_walk(shooter->sprite);
    }
    sprite_update_all(g_game_sprites, 2);
}

/** @brief Returns the byte at +0x1a of a state block (called with DOS 0x2101c0 by object_fire_phaser).
 *  @note [asm] DOS 0xabca4. Probably an inline accessor of a class, emitted as a function by this unoptimised build. */
byte object_byte_1a(byte *state)
{
    return state[0x1a];
}

/** @brief Returns the address of +0x70 of a sprite (called by object_fire_phaser).
 *  @note [asm] DOS 0xabcc4. Probably an inline accessor, as object_byte_1a. */
byte *object_sprite_70(Sprite *sprite)
{
    return (unsigned char *)&sprite->offset_x;
}

/** @brief Returns the address of +0xa8 of a block (called by object_crew_hit_effect).
 *  @note [asm] DOS 0xabce4. Probably an inline accessor, as object_byte_1a. */
byte *object_address_a8(Sprite *block)
{
    return (unsigned char *)&block->last_x;
}
