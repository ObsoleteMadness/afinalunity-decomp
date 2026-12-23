/** @file result.cpp
 *  @brief Runs the results of a script entry (ALTER, REACTION, COMMAND, SCREEN, ...) and tests conditions.
 *
 *  Original source file `..\newobj\result.cpp`, built without optimisation; its code runs from DOS 0xa26ec to 0xa630c and
 *  its strings start at 0xff3b4 (after screen.cpp's pool and its padding). result_run_list calls the handler for each
 *  result through the table at DOS 0x1683ec, in Result::type order. Each handler logs its
 *  name and the result's order and returns RESULT_STOP_HERE when the result ends the entry.
 *  The records are declared in results.h; docs/engine/script-vm.md describes what each result does. */
#include "codes.h"
#include "platform.h"
#include "choice_window.h"
#include "diff.h"
#include "energize.h"
#include "lists.h"
#include "object.h"
#include "results.h"
#include "sprite.h"
#include "trace.h"
#include "trigger.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern int g_screen_width;  /**< DOS 0x105340 */

/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern int g_screen_height;  /**< DOS 0x105344 */

int config_error_exit_code();
void sttng_fatal_error(int code, char *message, int unused);
void mem_free(void *data, const char *file, int line);
void *util_alloc_zeroed(unsigned size, const char *file, int line);
void util_free(void *data);

void regions_enable(int region);
void regions_disable(int region);
void sprite_set_path(void *sprite, int count, PathStep *steps, int perspective);
void movie_play_by_id(int movie);
void cpputils_show_palette();
void cpputils_clear_screen(int color);
void screen_mark_dirty(int left, int top, int right, int bottom);
void sounds_play_cue_blocking(int sound);
void astro_mark_body(int index);
void bridge_wait_ticks(int index);
class SHIPUNIT;
void damage_modify_system(SHIPUNIT *ship, int system, int command);
void gl_reset_all_damage();
void computer_record_indexed_reading(void *computer, int index);
void computer_hide_indexed_entry(void *computer, int index);
void computer_show_indexed_entry(void *computer, int index);
int speeches_announce_hail();
void talk_parse_reference(char *talk, short *conversation, short *situation);
void converse_apply_change_act(int world, int conversation, int response, int state, int action);
unsigned object_perform_action(Object *object, char action, int who, int other, int x, int y);

extern char g_movies_enabled;    /**< DOS 0x18955b */
extern char g_ending_requested;          /**< DOS 0x21066c set by GENERAL 1xxx */
extern void *g_computer_screen;         /**< DOS 0x2107d8 */
extern int g_hail_target_id; /**< DOS 0x21157c */
extern short g_hail_conversation;   /**< DOS 0x211580 */
extern short g_hail_situation;   /**< DOS 0x211582 */
extern signed char g_hail_type;  /**< DOS 0x211584 */
extern NewwinsWindow g_main_window;     /**< DOS 0x18aa44 */

/** Logs a result's name and order, as each handler does first. */
#define RESULT_TRACE(name, result) trace(">   " name " result -- order: %d,%d\n", (result)->counter4, (result)->counter2)

/* object.cpp, diff.cpp, awayteam.cpp */
void object_rebuild_presence(Object *object);
void object_queue_op(Object *object, int operation);
void object_talk_fallback(int who, Object *object);
void talk_dispatch_line(int world, Object *my, int who, char *text, int voice_group, int voice_subgroup, int voice_id);
int diff_find_screen(int object_id);
void diff_remove_screen(int object_id);
void diff_record_screen_move(Object *object, int screen);
void awayteam_inventory_add(int id);
void awayteam_inventory_remove(int id);
void awayteam_current_person_set(int next);
void awaycurs_depth_scale_at(char mode, int x, int y, dword *region, short *out);
/* sprite.cpp and the window code */
void sprite_set_scale(void *sprite, int region);
void sprite_place(void *sprite, int x, int y, int unused);
void sprite_hide(void *sprite);
void sprite_set_animation(void *sprite, int anim);
void sprite_free_path(void *sprite);
int sprite_get_animation(void *sprite);
void screen_update_frame();
int sprite_get_flags(Sprite *sprite);
class Sprite;
void newwins_sprite_show(Sprite *sprite);
class NewwinsWindow;
void newwins_set_layer(NewwinsWindow *sprite, int depth);
void astro_set_ship_place(int position);
void bridge_refresh_viewscreen_ship();

void awayteam_walk_to(Object *member, short *position, int on_arrival);
void awayteam_set_combadge_state(int hidden, int can_call_ship);
void awaycurs_set_hint_timer(int advice, int timer);
void sounds_fade(int channel, int mode);

extern Sprite *g_turned_sprite;             /**< DOS 0x2114dc cleared when a SCREEN result goes to world 0 */
extern int g_action_who;            /**< DOS 0x2115bc [inf] the object the away team gathers at */
extern int g_course_pending;         /**< DOS 0x210350 set when an ALTER moves the Enterprise */
extern int g_course_warp;       /**< DOS 0x210354 */
extern void *g_galaxy_moves;   /**< DOS 0x2115cc list of UniverseMove */

void sounds_service();

/* the condition test's helpers */
Object *object_find_loaded(int id);                       /**< DOS 0xa9023 */
void object_queue_delayed(CTX *ctx, int queue);          /**< DOS 0xaa8fa */
void *object_who_can(int mask);                            /**< DOS 0xa78a5 list of the crew members */
int util_random_below(int limit);                          /**< DOS 0x281dd */
void *sound_load_sample(const char *name, char decode, char loop);   /**< DOS 0x21f54 */
char sound_is_playing(void *sample);                       /**< DOS 0x225b8 */
void sound_play(void *sample, int volume);         /**< DOS 0x22350 */
int sound_get_volume();                             /**< DOS 0x124dc the effects volume [inf] */
extern void *g_away_tricorder_sound;                            /**< DOS 0x20fd8c */

/** A result handler: `result` is the record its Result::type names. */
typedef int (*ResultHandler)(CTX *ctx, void *result);
extern ResultHandler g_result_handlers[];

unsigned result_check_condition(CTX *ctx, Cond *condition);
int result_run_list(CTX *ctx, void *results);

/** @brief Runs a list of entries (MajorOrd): each entry whose condition passes (or that has none) runs its results,
 *  until one returns RESULT_STOP_HERE.
 *  @return the RESULT_* bits; RESULT_RAN is set when any entry ran. Only the bits in 0xa004 carry from one entry to the
 *  next; the condition's bits other than 0x8000 and 0x2000 keep an entry from running.
 *  @note [asm] DOS 0xa26ec, the first function of result.cpp (formerly result_run_entries). */
unsigned result_run_entries(CTX *ctx, void *entries)
{
    MajorOrd *entry;
    ListNode *node;
    unsigned status = 0;

    for (node = (ListNode *)entries; node != 0 && (status & RESULT_STOP_HERE) == 0; node = node->next) {
        entry = (MajorOrd *)node->data;
        status &= 0xa004;
        if (entry->condition != 0) {
            status |= result_check_condition(ctx, entry->condition);
            if ((status & 0xffff5fff) == 0) {
                status |= result_run_list(ctx, entry->results);
                status |= RESULT_RAN;
            }
        } else {
            status |= result_run_list(ctx, entry->results);
            status |= RESULT_RAN;
        }
    }
    return status;
}

/** @brief Runs the results of an entry in order until one returns a non-zero status, which it returns.
 *  @note [asm] DOS 0xa27a7. A result type outside 0..12 is logged with the CTX and skipped. */
int result_run_list(CTX *ctx, void *results)
{
    Result *result;
    ListNode *node;
    int status = 0;

    for (node = (ListNode *)results; node != 0 && status == 0; node = node->next) {
        sounds_service();
        result = (Result *)node->data;
        if (result->type < 0 || result->type > RESULT_ENCOUNTER) {
            CTX *c;

            trace("ERROR!  Synchronization lost!  Result type %d is unknown!\n", result->type);
            c = ctx;
            trace("CTX: my %lx ", c->my != 0 ? c->my->id : -1);
            trace("action %d ", c->action);
            trace("other %x ", c->other);
            trace("who %x ", c->who);
            trace("x,y %hd, %hd ", c->x, c->y);
        } else {
            status |= g_result_handlers[result->type](ctx, result);
        }
    }
    return status;
}

/** A sprite of sprite.cpp: only its destructor is called here. */

struct Object;
Object *newwins_sprite_get_object(Sprite *sprite);
void object_phaser_hit(Object *object, int direction, int damage);
void object_fire_phaser(Object *my, Object *target);
void awaycurs_entrance_position(int screen, int entrance, int slot, int *x, int *y);

/** The original's fatal-error idiom: logs the message, the file and line, and ends the game. */
#define result_fatal(message, line)                                                 \
    trace("%s\n", message);                                                         \
    trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\newobj\\result.cpp", line); \
    sttng_fatal_error(0, message, config_error_exit_code())

/* Defined below. */
void result_move_object(Object *object, int stand);
void result_reaction_beam(Object *object);
void result_alter_get_object(Object *object);
void result_alter_drop_object(Object *object);
void result_alter_activate(Object *object);
void result_alter_deactivate(Object *object);
void result_alter_walk_unsupported(Object *object);
void result_stop_walking(Object *object);
void result_alter_stun(Object *object);
void result_alter_unstun(Object *object);

/** A point in the galaxy. */
struct Point3 {
    int x, y, z;
};

/** An object moving in the galaxy, made by an ALTER result (0x24 bytes, on the list at 0x2115cc). */
struct UniverseMove {
    int object;                  /**< +0x00 Object::id */
    dword start;                 /**< +0x04 g_game_clock when the move started */
    int speed;                   /**< +0x08 always 0x19938 */
    Point3 from;                 /**< +0x0c */
    Point3 to;                   /**< +0x18 */
};

/** 1 when `bit` is set in `value`: the original tests each flag through a 0/1 temporary. */
#define IS_SET(value, bit) (((value) & (bit)) ? 1 : 0)

/** @brief ALTER: changes the target object: position, depth, galaxy position, flags (get, drop, activate, stun ...), timer,
 *  sprite or animation, talk string or name, state, an entry's condition, and the voice of its talk.
 *  @return 2 when there is no object to alter, RESULT_STOP_HERE when the result ends the entry, otherwise 0.
 *  @note [asm] DOS 0xa28e6. Moving the bridge object 0x5f0100 in the galaxy moves the Enterprise (astro); any other object
 *  gets a UniverseMove on the list at 0x2115cc. */
int result_alter(CTX *ctx, AlterR *result)
{
    Object *object = 0;

    if (result->target != -1) {
        if (result->target == 0x10) {
            object = object_find(ctx->who);
        } else {
            object = object_find(result->target);
        }
    }
    if (object == 0) {
        trace("No object to alter in %x.\n", ctx->my->id);
        return 2;
    }
    if (result->x != -1 && result->y != -1) {
        object->x = result->x;
        object->y = result->y;
        object->z = result->z;
        if (object->sprite != 0) {
            if (object->spriteKind == 1) {
                if (!g_vmstate->flag0) {
                    short region;

                    awaycurs_depth_scale_at(2, object->x, object->y, &object->region, &region);
                    sprite_set_scale(object->sprite, region);
                } else {
                    object->region = -1;
                }
                sprite_place(object->sprite, result->x, result->y, 0);
            } else if (object->spriteKind == 0) {
                trace("window move attempted");
            }
        }
    }
    if (result->z != -1) {
        if (object->sprite != 0) {
            newwins_set_layer(object->sprite, -result->z);
        }
        object->layer = result->z;
    }
    if (result->universe_x != -1) {
        if (object->id == 0x5f0100) {
            int position;

            position = result->universe_x * 1000000 + result->universe_y * 1000 + result->universe_z;
            astro_set_ship_place(position);
            g_course_pending = 1;
            if (result->x != -1) {
                g_course_warp = result->x;
            }
        } else {
            UniverseMove *move;

            move = (UniverseMove *)util_alloc_zeroed(sizeof(UniverseMove), "..\\newobj\\result.cpp", 0x1a0);
            move->object = object->id;
            move->start = g_game_clock;
            move->speed = 0x19938;
            move->from = *(Point3 *)&object->universeX;
            move->to = *(Point3 *)&result->universe_x;
            g_galaxy_moves = lists_push_front(g_galaxy_moves, move);
        }
    }
    if (result->flags.fields.bits) {
        if (IS_SET(result->flags.packed, ALTER_GET)) {
            result_alter_get_object(object);
        }
        if (IS_SET(result->flags.packed, ALTER_DROP)) {
            result_alter_drop_object(object);
        }
        if (IS_SET(result->flags.packed, ALTER_ACTIVATE)) {
            result_alter_activate(object);
        }
        if (IS_SET(result->flags.packed, ALTER_DEACTIVATE)) {
            result_alter_deactivate(object);
        }
        if (IS_SET(result->flags.packed, ALTER_USE_SELECTED)) {
            object_perform_action(ctx->my, 5, g_vmstate->selected->id, -1, -1, -1);
        }
        if (IS_SET(result->flags.packed, ALTER_STOP_WALKING)) {
            result_stop_walking(object);
        }
        if (IS_SET(result->flags.packed, ALTER_WALK)) {
            result_alter_walk_unsupported(object);
        }
        if (IS_SET(result->flags.packed, ALTER_STUN)) {
            result_alter_stun(object);
        }
        if (IS_SET(result->flags.packed, ALTER_UNSTUN)) {
            result_alter_unstun(object);
        }
    }
    if (result->voice_id != -1) {
        object->voiceId = result->voice_id;
        object->voiceSubgroup = result->voice_subgroup;
        object->voiceGroup = result->voice_group;
    }
    if (result->exit_cursor != -1) {
        object->exitCursor = result->exit_cursor;
    }
    if (result->exit_flags != -1) {
        object->exitFlags = result->exit_flags;
    }
    if (result->flags.fields.timer != -1) {
        if (result->flags.fields.timer == 0) {
            object->timerDeadline = 0;
            object->timer = -1;
            if (lists_find_node(g_vmstate->lists[L_TIMED], object) != 0) {
                g_vmstate->lists[L_TIMED] = lists_remove(g_vmstate->lists[L_TIMED], object);
            }
        } else {
            object->timer = result->flags.fields.timer;
            object->timerDeadline = g_game_clock + object->timer * 0x123;
            if (IS_SET(object->flags.packed, 0x20) && object->screen == g_vmstate->screen) {
                if (lists_find_node(g_vmstate->lists[L_TIMED], object) == 0) {
                    g_vmstate->lists[L_TIMED] = lists_push_front(g_vmstate->lists[L_TIMED], object);
                }
            }
        }
    }
    if (result->anim != -1) {
        int anim;

        anim = result->anim;
        if (anim >= 31000) {
            object->spriteId = result->anim - 31000;
        } else {
            if (anim >= 29000) {
                anim -= 30000;
            }
            object->anim = anim;
            if (object->sprite != 0) {
                if (object->spriteKind == 1) {
                    if (anim < 0) {
                        sprite_hide(object->sprite);
                    } else {
                        short width;
                        short height;

                        width = object->width;
                        height = object->height;
                        newwins_sprite_show(object->sprite);
                        sprite_set_animation(object->sprite, anim);
                        object->width = width;
                        object->height = height;
                        if (result->anim != anim) {
                            do {
                                ((QuestionWindow *)&g_main_window)->run(9);
                                screen_update_frame();
                                if (sprite_get_flags(object->sprite) & 4) {
                                    break;
                                }
                            } while (sprite_get_animation(object->sprite) == anim && (sprite_get_flags(object->sprite) & 4) == 0);
                        }
                    }
                } else {
                    trace("Bad bitmap value.  No sprite");
                }
            } else if (object->id == 0x5f0100) {
                bridge_refresh_viewscreen_ship();
            }
        }
    }
    if (result->hail[0]) {
        if (result->hail[0] == '1') {
            if (result->hail[1] == '@') {
                int who;

                if (ctx->who >= 0x10) {
                    who = g_vmstate->selectedId;
                } else {
                    who = ctx->who;
                }
                talk_dispatch_line(ctx->my->id >> 16, ctx->my, who, result->hail + 1, ctx->my->voiceGroup, ctx->my->voiceSubgroup, ctx->my->voiceId);
            } else if (IS_SET(object->flags.packed, 0x20)) {
                talk_dispatch_line(ctx->my->id >> 16, ctx->my, result->target, result->hail + 1, result->voice_group,
                            result->voice_subgroup, result->voice_id);
            }
        } else {
            strcpy(object->talk, result->hail);
            object->voiceGroup = result->voice_group;
            object->voiceSubgroup = result->voice_subgroup;
            object->voiceId = result->voice_id;
            if (object->talk[0x62] == '-') {
                char *p;

                p = &object->talk[0x61];
                while (*p != '-') {
                    p--;
                }
                p--;
                while (*p != '-') {
                    p--;
                }
                p--;
                while (*p == ' ' && object->talk < p) {
                    p--;
                }
                *p = 0;
            }
        }
    }
    if (result->name[0]) {
        strcpy(object->name, result->name);
    }
    if (result->state != -1) {
        object->state = result->state;
    }
    if (result->entry_change != -1) {
        void *list;
        ListNode *node;
        MajorOrd *entry;

        list = object->entries[result->entry_list];
        for (node = (ListNode *)list; node != 0; node = node->next) {
            entry = (MajorOrd *)node->data;
            if (result->entry_id == entry->id) {
                entry->condition->counter = result->entry_value;
                entry->condition->counter_mode = result->entry_list;
            }
        }
    }
    if (result->play_description) {
        object_talk_fallback(ctx->who, object);
    }
    object->dirty |= OBJ_DIRTY_CORE;
    object->record_diffs();
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief REACTION: picks the objects it acts on (the target, the one acting, the away team, or one member at random),
 *  then either hits them with a phaser (damage; 0x7f revives the stunned) or beams, moves, stuns or kills them.
 *  @return 0 when there is nothing to act on, RESULT_STOP_HERE when the result ends the entry, otherwise 0.
 *  @note [asm] DOS 0xa32ca. Only sprites of game objects (spriteKind 1) are collected. Beaming to another world fails
 *  unless it is the ship (world 0): the crew leaves the away team and their sprites are destroyed. */
int result_reaction(CTX *ctx, ReactR *result)
{
    Object *object;
    void *sprites[8];
    ListNode *node;
    unsigned i;
    Object *target;
    unsigned count = 0;
    int x;
    int y;
    int region;
    signed char effect;

    RESULT_TRACE("React", result);
    switch (result->target_type) {
    case REACT_TARGET:
        object = object_find(result->target);
        if (object != 0) {
            if (object->sprite == 0) {
                object->screen = g_vmstate->screen;
                object_rebuild_presence(object);
            }
            if (object->spriteKind == 1) {
                count = 1;
                sprites[0] = object->sprite;
            }
            object->dirty |= OBJ_DIRTY_CORE;
        }
        break;
    case REACT_WHO:
        if (ctx->who != -1) {
            Object *who;

            who = object_find(ctx->who);
            if (who->spriteKind == 1) {
                count = 1;
                sprites[0] = who->sprite;
            }
            who->dirty |= OBJ_DIRTY_CORE;
        }
        break;
    case REACT_AWAY_TEAM:
        for (node = (ListNode *)g_vmstate->awayTeam; node != 0; node = node->next) {
            object = (Object *)node->data;
            if (object->spriteKind == 1) {
                sprites[count++] = object->sprite;
            }
            object->dirty |= OBJ_DIRTY_CORE;
        }
        for (node = (ListNode *)g_vmstate->stunnedCrew; node != 0; node = node->next) {
            object = (Object *)node->data;
            if (object->screen == g_vmstate->screen) {
                if (object->spriteKind == 1) {
                    sprites[count++] = object->sprite;
                }
                object->dirty |= OBJ_DIRTY_CORE;
            }
        }
        break;
    case REACT_RANDOM_MEMBER: {
        int members;
        int index;

        members = 0;
        for (node = (ListNode *)g_vmstate->awayTeam; node != 0; node = node->next) {
            object = (Object *)node->data;
            if (object->spriteKind == 1) {
                members++;
                sprites[count++] = object->sprite;
            }
        }
        if (members == 0) {
            return 0;
        }
        index = (rand() >> 8) % members;
        count = 1;
        sprites[0] = sprites[index];
        newwins_sprite_get_object((Sprite *)sprites[0])->dirty |= OBJ_DIRTY_CORE;
        break;
    }
    default:
        trace("ERROR: %s\nFILE: %s\nLINE: %d\n", "Oh fuck!  This beam react type is not implemented.", "..\\newobj\\result.cpp", 0x2db);
        break;
    }
    if (count == 0) {
        trace("No react object in %x\n", ctx->my->id);
        return 0;
    }
    if (result->damage_amount) {
        for (i = 0; i < count; i++) {
            target = newwins_sprite_get_object((Sprite *)sprites[i]);
            if (result->damage_amount != 0x7f) {
                if (result->effect) {
                    object_fire_phaser(ctx->my, target);
                }
                object_phaser_hit(target, sprite_get_animation(target->sprite) % 12, result->damage_amount);
                if (target->phaser != 0 && target->phaser->health <= target->phaser->stun_health) {
                    result_reaction_beam(target);
                }
            } else if (target->phaser != 0 && target->phaser->health <= target->phaser->stun_health) {
                target->phaser->health = target->phaser->stun_health + 1;
                result_move_object(target, 1);
                target->state = 1;
            }
        }
    } else {
        switch (result->action_type) {
        case REACT_BEAM: {
            int same_screen = result->dest_screen == g_vmstate->screen;

            effect = !result->effect ? (signed char)0 : (signed char)1;
            if (result->dest_world != -1 && result->dest_world != g_vmstate->world) {
                if (result->dest_world == 0) {
                    energize_run_sprite_effect((int *)sprites, count, 1, 0, effect);
                    for (i = 0; i < count; i++) {
                        if (result->dest_world == 0) {
                            object = newwins_sprite_get_object((Sprite *)sprites[i]);
                            g_vmstate->awayTeam = lists_remove(g_vmstate->awayTeam, object);
                            g_vmstate->stunnedCrew = lists_remove(g_vmstate->stunnedCrew, object);
                            g_vmstate->lists[L_ORIGINAL_TEAM] = lists_remove(g_vmstate->lists[L_ORIGINAL_TEAM], object);
                            g_vmstate->crewAboard = lists_append(g_vmstate->crewAboard, object);
                            if (object != 0) {
                                object->sprite = 0;
                                object->screen = 0xff;
                                object->region = 0xfe;
                            }
                            delete (Sprite *)sprites[i];
                        }
                    }
                    if (result->target_type == REACT_AWAY_TEAM) {
                        sounds_fade(2, 3);
                    }
                } else {
                    trace("Interworld beaming now supported yet");
                    result_fatal("aborting", 0x328);
                }
            } else {
                if (result->dest_entrance == -1) {
                    trace("No entrance ID");
                    result_fatal("aborting", 0x32f);
                }
                if (!same_screen) {
                    energize_run_sprite_effect((int *)sprites, count, 1, 0, effect);
                    for (i = 0; i < count; ++i) {
                        if (result->dest_world != 0) {
                            awaycurs_entrance_position(result->dest_screen, result->dest_entrance, i, &x, &y);
                            sprite_place(sprites[i], x, y, 0);
                        } else {
                            x = 0x140;
                            y = 0xf0;
                        }
                        sprite_hide(sprites[i]);
                        object = newwins_sprite_get_object((Sprite *)sprites[i]);
                        if (object != 0) {
                            object->screen = result->dest_screen;
                            object->x = x;
                            object->y = y;
                            if (object->id < 0x10) {
                                result_reaction_beam(object);
                            } else {
                                if (diff_find_screen(object->id) != -1) {
                                    diff_remove_screen(object->id);
                                }
                                diff_record_screen_move(object, result->dest_screen);
                            }
                            sprite_hide(object->sprite);
                        }
                    }
                } else {
                    for (i = 0; i < count; ++i) {
                        if (result->dest_world != 0) {
                            awaycurs_entrance_position(g_vmstate->screen, result->dest_entrance, i, &x, &y);
                            sprite_place(sprites[i], x, y, 0);
                        }
                        object = newwins_sprite_get_object((Sprite *)sprites[i]);
                        if (object != 0) {
                            object->screen = result->dest_screen;
                            if (result->dest_world != 0) {
                                awaycurs_depth_scale_at(2, x, y, &object->region, (short *)&region);
                            }
                            if (object->walkType == 1) {
                                sprite_set_scale(object->sprite, region);
                            }
                            if (object->id < 0x10) {
                                result_move_object(object, 0);
                            } else {
                                if (diff_find_screen(object->id) != -1) {
                                    diff_remove_screen(object->id);
                                }
                                diff_record_screen_move(object, result->dest_screen);
                            }
                            if (object->phaser != 0 && object->phaser->health <= object->phaser->stun_health) {
                                result_reaction_beam(object);
                            }
                        }
                    }
                    energize_run_sprite_effect((int *)sprites, count, 0, 0, effect);
                }
            }
            break;
        }
        case REACT_MOVE: {
            Object *moved;
            int moved_region;

            for (i = 0; i < count; i++) {
                sprite_place(sprites[i], result->dest_x, result->dest_y, 0);
                moved = newwins_sprite_get_object((Sprite *)sprites[i]);
                if (moved != 0) {
                    moved->x = result->dest_x;
                    moved->y = result->dest_y;
                    awaycurs_depth_scale_at(2, moved->x, moved->y, &moved->region, (short *)&moved_region);
                    if (moved->walkType == 1) {
                        sprite_set_scale(moved->sprite, moved_region);
                    }
                    moved->screen = g_vmstate->screen;
                    if (moved->id < 0x10) {
                        result_move_object(moved, 0);
                    } else {
                        if (diff_find_screen(moved->id) != -1) {
                            diff_remove_screen(moved->id);
                        }
                        diff_record_screen_move(moved, g_vmstate->screen);
                    }
                    if (moved->phaser != 0 && moved->phaser->health <= moved->phaser->stun_health) {
                        result_reaction_beam(moved);
                    }
                }
            }
            effect = !result->effect ? (signed char)0 : (signed char)1;
            energize_run_sprite_effect((int *)sprites, count, 0, 0, effect);
            break;
        }
        case REACT_STUN:
            for (i = 0; i < count; i++) {
                target = newwins_sprite_get_object((Sprite *)sprites[i]);
                trace("Stun object %s.\n", target->name);
                if (target->phaser != 0 && target->phaser->health > target->phaser->stun_health) {
                    if (result->effect) {
                        object_fire_phaser(ctx->my, target);
                    }
                    object_phaser_hit(target, sprite_get_animation(target->sprite) % 12,
                                      target->phaser->health - target->phaser->stun_health + 1);
                }
                if (target->phaser != 0 && target->phaser->health <= target->phaser->stun_health) {
                    result_reaction_beam(target);
                }
            }
            break;
        case REACT_KILL:
            for (i = 0; i < count; i++) {
                target = newwins_sprite_get_object((Sprite *)sprites[i]);
                trace("Kill object %s.\n", target->name);
                if (target->phaser != 0 && target->phaser->health) {
                    if (result->effect) {
                        object_fire_phaser(ctx->my, target);
                    }
                    object_phaser_hit(target, sprite_get_animation(target->sprite) % 12, target->phaser->health);
                }
                if (target->phaser != 0 && target->phaser->health <= target->phaser->stun_health) {
                    result_reaction_beam(target);
                }
            }
            break;
        }
    }
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief COMMAND: makes an object perform an action (walk, use, get, look) on another.
 *  @note [asm] DOS 0xa3ff5. A target of 0x10 means the selected crew member, 0x20 the one acting. */
int result_command(CTX *ctx, CommandR *result)
{
    Object *object = 0;
    int who;

    RESULT_TRACE("Command", result);
    if (result->target[0] != -1) {
        object = object_find(result->target[0]);
    }
    if (result->target[1] == 0x10) {
        who = g_vmstate->selectedId;
    } else if (result->target[1] == 0x20) {
        who = ctx->who;
    } else {
        who = result->target[1];
    }
    trace("[COMMAND]  ");
    object_perform_action(object, result->command, who, result->target[2], (short)result->target_x, (short)result->target_y);
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief SCREEN: moves to another world, screen or entrance; changes the advice (for now, or in a screen's startup) and
 *  a screen's startup arguments.
 *  @note [asm] DOS 0xa40ec. With entrance bit 0x40 off the ship, the away team first walks to the lead and the game waits
 *  0x61 clock units (1/3 s). The test of new_advice_id and startup after the startup search has no effect in the original. */
int result_screen(CTX *ctx, ScreenR *result)
{
    RESULT_TRACE("Screen", result);
    if (result->new_world != -1 || result->new_screen != -1) {
        if (result->new_world != -1) {
            g_vmstate->world = result->new_world;
            if (result->new_world == 0) {
                if (result->new_screen == -1) {
                    result->new_screen = 0;
                }
                if (result->new_entrance == -1) {
                    result->new_entrance = 0;
                }
                g_turned_sprite = 0;
            }
        }
        if (g_vmstate->world != 0 && g_vmstate->world != 0x5f) {
            /* The original tests the bit through a dword (`test byte`), as result_alter tests its flags. */
            if (result->new_entrance != -1 && (*(int *)&result->new_entrance & 0x40)) {
                Object *lead;
                ListNode *node;
                Object *member;
                short position[2];
                int deadline;
                int now;

                lead = object_find(g_action_who);
                for (node = (ListNode *)g_vmstate->awayTeam; node != 0; node = node->next) {
                    member = (Object *)node->data;
                    if (member != lead) {
                        position[0] = lead->x;
                        position[1] = lead->y;
                        awayteam_walk_to(member, position, 0);
                    }
                }
                deadline = g_game_clock + 0x61;
                for (now = g_game_clock; now < deadline; now = g_game_clock) {
                    ((QuestionWindow *)&g_main_window)->run(9);
                }
                for (node = (ListNode *)g_vmstate->awayTeam; node != 0; node = node->next) {
                    member = (Object *)node->data;
                    if (member->sprite != 0) {
                        sprite_free_path(member->sprite);
                    }
                }
            }
        } else if (result->new_screen != -2) {
            awayteam_set_combadge_state(0, 1);
        }
        if (result->new_screen != -1) {
            g_vmstate->screen = (byte)result->new_screen;
        }
        g_vmstate->nextEntrance = result->new_entrance;
        g_vmstate->flag0 = 1;
        if (g_vmstate->world > 0 && g_vmstate->world < 0x10) {
            sounds_fade(2, 3);
        }
    }
    if (result->advice_screen != -1) {
        ScreenStartup *startup;
        WorldScreenNode *node;
        WorldScreen *screen;

        startup = 0;
        for (node = g_world_screens; node != 0; node = node->next) {
            screen = node->data;
            if (result->advice_screen == screen->screen) {
                startup = &screen->startup;
                break;
            }
        }
        if (result->new_advice_id && startup) {
        }
        trace("Setting advice number in screen startup to %d.\n", result->new_advice_id);
        startup->argument_1c = result->new_advice_id;
        if (result->new_advice_timer != -1 && startup != 0) {
            startup->argument_1e = result->new_advice_timer;
        }
        if (startup != 0) {
            diff_record_startup(startup);
        }
    } else if (result->new_advice_id != -1) {
        trace("DoChangeAdvice -- temp change -- to %d.\n", result->new_advice_id);
        awaycurs_set_hint_timer(result->new_advice_id, result->new_advice_timer);
    }
    if (result->startup.screen != -1) {
        diff_record_startup(&result->startup);
    }
    if (result->changed_screen != -1) {
        ScreenStartup *found;
        WorldScreenNode *node;
        WorldScreen *screen;
        ScreenStartup startup;

        found = 0;
        for (node = g_world_screens; node != 0; node = node->next) {
            screen = node->data;
            if (result->changed_screen == screen->screen) {
                found = &screen->startup;
                break;
            }
        }
        if (found == 0) {
            startup.screen = result->changed_screen;
            startup.target = -1;
            startup.action = 0xff;
            startup.actor = -1;
            startup.other = -1;
            startup.argument_14 = -1;
            startup.argument_18 = -1;
            startup.argument_1c = -1;
            startup.argument_1e = -1;
            startup.argument_20 = result->changed_argument_20;
            startup.argument_21 = result->changed_argument_21;
            startup.argument_22 = result->changed_argument_22;
        } else {
            diff_apply_startup(found);
            startup = *found;
            if (result->changed_argument_20 != -1) {
                startup.argument_20 = result->changed_argument_20;
            }
            if (result->changed_argument_21 != -1) {
                startup.argument_21 = result->changed_argument_21;
            }
            if (result->changed_argument_22 != -1) {
                startup.argument_22 = result->changed_argument_22;
            }
        }
        diff_record_startup(&startup);
    } else if (g_vmstate->world != 0 && g_vmstate->world != 0x5f) {
        awayteam_set_combadge_state(result->changed_argument_22, result->changed_argument_21);
    } else if (result->new_screen != -2) {
        awayteam_set_combadge_state(0, 1);
    }
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief PATH: enables and disables walk regions and gives the running object a path to walk.
 *  @note [asm] DOS 0xa45f0. The step count starts uninitialised in the original (the frame slot is never set). */
int result_path(CTX *ctx, PathR *result)
{
    unsigned i;
    unsigned steps;

    RESULT_TRACE("Path", result);
    for (i = 0; i < 4; i++) {
        if (result->enable[i] != -1) {
            regions_enable(result->enable[i]);
        }
        if (result->disable[i] != -1) {
            regions_disable(result->disable[i]);
        }
    }
    if (result->steps[0].x != -1) {
        while (result->steps[steps].x != -1 && steps < 6) {
            steps++;
        }
        if (ctx->my->sprite != 0 && ctx->my->spriteKind == 1) {
            sprite_set_path(ctx->my->sprite, steps, result->steps, 0);
        }
    }
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief GENERAL: plays a movie or a sound, or runs a numbered engine action (type * 1000 + index).
 *  @note [asm] DOS 0xa471b. Types: 1 ends the game, 2 astro, 3 bridge, 4 restarts the timers, 7 repairs the ship,
 *  8-10 the computer. Others are a fatal error. */
int result_general(CTX *ctx, GeneralR *result)
{
    RESULT_TRACE("General", result);
    if (result->movie_id != -1 && g_movies_enabled) {
        movie_play_by_id(result->movie_id);
        if (g_vmstate->world == 0 || g_vmstate->world == 0x5f || !g_vmstate->flag0) {
            cpputils_show_palette();
            screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
        } else {
            cpputils_show_palette();
            cpputils_clear_screen(0x80);
        }
    }
    if (result->sound_id != -1) {
        sounds_play_cue_blocking(result->sound_id);
    }
    if (result->option_flag != -1) {
        if (result->option_flag) {
            result->option_flag = 1;
        } else {
            result->option_flag = 0;
        }
    }
    if (result->misc != -1) {
        int type;
        int index;

        type = result->misc / 1000;
        index = result->misc % 1000;
        trace(">      Misc result: type is %d, index is %d.\n", type, index);
        switch (type) {
        case GENERAL_SHOW_ENTRY:
            computer_show_indexed_entry(g_computer_screen, index);
            break;
        case GENERAL_END_GAME:
            g_ending_requested = 1;
            break;
        case GENERAL_MARK_BODY:
            astro_mark_body(index);
            break;
        case GENERAL_WAIT:
            bridge_wait_ticks(index);
            break;
        case GENERAL_RESTART_TIMERS:
            trigger_restart_timers();
            break;
        case GENERAL_REPAIR_SHIP:
            damage_modify_system(0, 0x100e, 1);
            gl_reset_all_damage();
            break;
        case GENERAL_RECORD_READING:
            computer_record_indexed_reading(g_computer_screen, index);
            break;
        case GENERAL_HIDE_ENTRY:
            computer_hide_indexed_entry(g_computer_screen, index);
            break;
        default:
            trace(">      Unknown Misc result: type is %d, index is %d.\n", type, index);
            trace(">      Show KyleG or SteveT NOW, or make note of previous mono print stuff.\n");
            sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
            break;
        }
    }
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief BEAMDOWN: sets (or clears) where the transporter beams the away team down.
 *  @note [asm] DOS 0xa49bb. */
int result_beamdown(CTX *ctx, BeamR *result)
{
    RESULT_TRACE("Beam down", result);
    if (result->world_id != -1) {
        if (result->world_id) {
            g_vmstate->beamWorld = result->world_id;
            g_vmstate->beamScreen = result->screen_id;
            g_vmstate->beamEntrance = 0;
        } else {
            g_vmstate->beamScreen = -1;
            g_vmstate->beamWorld = -1;
            g_vmstate->beamEntrance = -1;
        }
    }
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief TRIGGER: enables or disables a trigger; enabling a timer restarts it.
 *  @note [asm] DOS 0xa4a86. The test of enable_trigger against -1 is always true (an unsigned byte). */
int result_trigger(CTX *ctx, TriggerR *result)
{
    Trigger *trigger;

    RESULT_TRACE("Trigger", result);
    trigger = trigger_find_by_id(result->trigger_id);
    if (trigger != 0) {
        if (result->enable_trigger != -1) {
            if (result->enable_trigger) {
                trigger->enabled = 1;
                if (trigger->kind == 1) {
                    trigger->timer.last = 0;
                }
            } else {
                trigger->enabled = 0;
            }
            trigger->changed = 1;
        }
    } else {
        trace("*****Invalid trigger id in object*****");
    }
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief COMMUNICATE: starts a hail. Hail types 7 and 8 (and none) take the conversation from the record;
 *  otherwise the target's talk string ("@conversation situation") gives it.
 *  @note [asm] DOS 0xa4b4f. */
int result_communicate(CTX *ctx, CommR *result)
{
    int unused;

    RESULT_TRACE("Comm", result);
    if (result->hail_type == -1 || result->hail_type == 7 || result->hail_type == 8) {
        g_hail_conversation = result->conversation_id;
        g_hail_situation = result->situation_id;
        g_hail_type = result->hail_type;
        g_hail_target_id = result->target;
    } else {
        Object *target;

        target = 0;
        if (result->target != -1) {
            target = object_find(result->target);
        }
        if (target != 0 && target->talk[0] != '@') {
            trace("ERROR: %s\nFILE: %s\nLINE: %d\n", "Invalid talk string for a hail (ie; no '@')", "..\\newobj\\result.cpp", 0x5c6);
        } else {
            if (target != 0) {
                short situation;
                short conversation;

                talk_parse_reference(target->talk, &conversation, &situation);
                g_hail_conversation = conversation;
                g_hail_situation = situation;
                g_hail_target_id = target->id;
            } else {
                g_hail_conversation = result->conversation_id;
                g_hail_situation = result->situation_id;
                g_hail_target_id = -1;
            }
            g_hail_type = result->hail_type;
        }
    }
    unused = speeches_announce_hail();
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief CONVERSATION: changes a response or state of a conversation (-1 world: the current world).
 *  @note [asm] DOS 0xa4cd4. */
int result_conversation(CTX *ctx, ConvR *result)
{
    int world;

    RESULT_TRACE("Conversation", result);
    if (result->world_id == -1) {
        world = (short)g_vmstate->world;
    } else {
        world = result->world_id;
    }
    converse_apply_change_act(world, result->conversation_id, result->response_id, result->state_id, result->action_id);
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief CHOICE: asks the question and runs the result list of the answer chosen.
 *  @note [asm] DOS 0xa4d91. */
int result_choice(CTX *ctx, ChoiceR *result)
{
    short answer;
    char *answers[3];
    int status = 0;
    QuestionWindow *window;

    RESULT_TRACE("Choice", result);
    answers[0] = result->choice[0];
    answers[1] = result->choice[1];
    answers[2] = 0;
    window = new ("..\\newobj\\result.cpp", 0x622) QuestionWindow(result->x, result->y, result->question, answers, result->target, 0);
    answer = window->run(1);
    delete window;
    ((QuestionWindow *)&g_main_window)->run(7);
    if (answer == 0) {
        if (result->branches[0] != 0) {
            status = result_run_list(ctx, result->branches[0]);
        }
    } else if (answer == 1) {
        if (result->branches[1] != 0) {
            status = result_run_list(ctx, result->branches[1]);
        }
    }
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return status;
}

/** @brief A ship result: kind 0 plays a movie; kind 1 (a computer show) is not supported.
 *  @note [asm] DOS 0xa4f28. Not in the dispatch table at 0x1683ec: no result type reaches it. */
int result_ship(CTX *ctx, ShipR *result)
{
    RESULT_TRACE("Ship", result);
    switch (result->kind) {
    case 0:
        movie_play_by_id(result->movie_id);
        cpputils_show_palette();
        screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
        screen_update_frame();
        break;
    case 1:
        trace("Computer Show not supported yet\n");
        break;
    }
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief A game result: only logged.
 *  @note [asm] DOS 0xa4fe8. Not in the dispatch table at 0x1683ec. */
int result_game(CTX *ctx, Result *result)
{
    RESULT_TRACE("Game", result);
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief PLANET: only logged.
 *  @note [asm] DOS 0xa5047. */
int result_planet(CTX *ctx, PlanetR *result)
{
    RESULT_TRACE("Planet", result);
    if (result->stop_here) {
        trace("Stop Here.\n");
        return RESULT_STOP_HERE;
    }
    return 0;
}

/** @brief ENCOUNTER (type 12): not implemented in the original.
 *  @note [asm] DOS 0xa50a6. */
int result_encounter(CTX *ctx, Result *result)
{
    RESULT_TRACE("Encounter", result);
    trace(">   Oh fuck!  Encounter react type not implemented.\n");
    return 0;
}

/** @brief Frees a list of entries: each entry's results, its condition, then the entries.
 *  @note [asm] DOS 0xa50f3. */
void result_free_entry_list(void *entries)
{
    ListNode *node;

    if (entries != 0) {
        for (node = (ListNode *)entries; node != 0; node = node->next) {
            MajorOrd *entry = (MajorOrd *)node->data;

            if (entry->results != 0) {
                lists_free(entry->results, (ListRelease)mem_free);
            }
            entry->results = 0;
            if (entry->condition != 0) {
                mem_free(entry->condition, "..\\newobj\\result.cpp", 0x6cd);
            }
            entry->condition = 0;
        }
        lists_free(entries, (ListRelease)mem_free);
    }
}

/** @brief ALTER flag 8: the object goes into the inventory.
 *  @note [asm] DOS 0xa5193. */
void result_alter_get_object(Object *object)
{
    if ((object->flags.packed & 0x40) == 0) {
        if (diff_find_screen(object->id) != -1) {
            diff_remove_screen(object->id);
        }
        object->screen = 0xff;
        awayteam_inventory_add(object->id);
        object->flags.fields.low |= 0x20;
        object->flags.fields.low |= 0x40;
        g_vmstate->lists[L_INVENTORY] = lists_push_front(g_vmstate->lists[L_INVENTORY], object);
        trace("Got object %x\n", object->id);
        object_rebuild_presence(object);
    }
}

/** @brief ALTER flag 4: the object leaves the inventory onto the current screen.
 *  @note [asm] DOS 0xa5235. */
void result_alter_drop_object(Object *object)
{
    if ((object->id >> 8 & 0xff) != g_vmstate->screen) {
        diff_record_screen_move(object, g_vmstate->screen);
    } else if (diff_find_screen(object->id) != -1) {
        diff_remove_screen(object->id);
    }
    object->screen = g_vmstate->screen;
    object->flags.fields.low &= 0xbf;
    awayteam_inventory_remove(object->id);
    g_vmstate->lists[L_INVENTORY] = lists_remove(g_vmstate->lists[L_INVENTORY], object);
    object_rebuild_presence(object);
    trace("Object %x is Dropped\n", object->id);
}

/** @brief Puts a crew member back on their feet in the away team (after a stun wears off or a beam).
 *  @note [asm] DOS 0xa52f8. With `stand` set the sprite plays the get-up animation first. */
void result_move_object(Object *object, int stand)
{
    if (object->id < 0x10) {
        if (stand) {
            sprite_set_animation(object->sprite, sprite_get_animation(object->sprite) < 0x42 ? 0x39 : 0x3a);
            object->anim = 0x4e;
            object->phaser->stunned = 0;
        }
        if (lists_find_node(g_vmstate->stunnedCrew, object) != 0) {
            g_vmstate->stunnedCrew = lists_remove(g_vmstate->stunnedCrew, object);
        }
        if (lists_find_node(g_vmstate->awayTeam, object) == 0) {
            g_vmstate->awayTeam = lists_append(g_vmstate->awayTeam, object);
        }
        if (diff_find_screen(object->id) != -1) {
            diff_remove_screen(object->id);
        }
        object->diff_record_phaser();
        object->dirty |= OBJ_DIRTY_CORE;
        object->record_diffs();
    }
}

/** @brief A crew member falls stunned: leaves the away team for the stunned crew.
 *  @note [asm] DOS 0xa5415. */
void result_reaction_beam(Object *object)
{
    if (object->id < 0x10) {
        if (lists_find_node(g_vmstate->stunnedCrew, object) == 0) {
            g_vmstate->stunnedCrew = lists_append(g_vmstate->stunnedCrew, object);
        }
        if (lists_find_node(g_vmstate->awayTeam, object) != 0) {
            g_vmstate->awayTeam = lists_remove(g_vmstate->awayTeam, object);
        }
        if (object->sprite != 0 && object->spriteKind == 1) {
            object_queue_op(object, 2);
            sprite_free_path(object->sprite);
        }
        if (diff_find_screen(object->id) != -1) {
            diff_remove_screen(object->id);
        }
        diff_record_screen_move(object, object->screen);
        if (object->id == g_vmstate->selectedId) {
            awayteam_current_person_set(1);
        }
        object->diff_record_phaser();
        object->dirty |= OBJ_DIRTY_CORE;
        object->record_diffs();
    }
}

/** @brief ALTER flag 0x100: activates the object.
 *  @note [asm] DOS 0xa5546. */
void result_alter_activate(Object *object)
{
    object->flags.fields.low |= 0x20;
    object_rebuild_presence(object);
    trace("Object %x is Activated\n", object->id);
}

/** @brief ALTER flag 0x80: deactivates the object and takes it off the timed, action and ship-inventory lists.
 *  @note [asm] DOS 0xa557d. */
void result_alter_deactivate(Object *object)
{
    bool held;

    held = (object->flags.packed & 0x40) != 0;
    object->flags.fields.low &= 0xdf;
    object->flags.fields.low &= 0xbf;
    if (lists_find_node(g_vmstate->lists[L_TIMED], object) != 0) {
        g_vmstate->lists[L_TIMED] = lists_remove(g_vmstate->lists[L_TIMED], object);
    }
    if (lists_find_node(g_vmstate->lists[L_ACTION_SQUARES], object) != 0) {
        g_vmstate->lists[L_ACTION_SQUARES] = lists_remove(g_vmstate->lists[L_ACTION_SQUARES], object);
    }
    if (lists_find_node(g_vmstate->lists[L_SHIP_INVENTORY], object) != 0) {
        g_vmstate->lists[L_SHIP_INVENTORY] = lists_remove(g_vmstate->lists[L_SHIP_INVENTORY], object);
    }
    trace("Object %x is Deactivated\n", object->id);
    if (held) {
        awayteam_inventory_remove(object->id);
    }
    object_rebuild_presence(object);
}

/** @brief ALTER flag 2: not supported in the original.
 *  @note [asm] DOS 0xa56a3. */
void result_alter_walk_unsupported(Object *object)
{
    trace("Walk Object not supported yet\n");
}

/** @brief ALTER flag 0x40: stops the object's walk.
 *  @note [asm] DOS 0xa56c2. */
void result_stop_walking(Object *object)
{
    if (object->sprite != 0 && object->spriteKind == 1) {
        object_queue_op(object, 2);
        sprite_free_path(object->sprite);
    }
}

/** @brief ALTER flag 0x20: stuns the object (a crew member stays in the away team).
 *  @note [asm] DOS 0xa570c. */
void result_alter_stun(Object *object)
{
    if (object->id < 0x10) {
        if (lists_find_node(g_vmstate->lists[L_ORIGINAL_TEAM], object) != 0) {
            if (lists_find_node(g_vmstate->awayTeam, object) == 0) {
                g_vmstate->awayTeam = lists_append(g_vmstate->awayTeam, object);
            }
        }
    } else {
        object->flags.fields.high |= 0x80;
        object_rebuild_presence(object);
    }
    g_vmstate->lists[L_ORIGINAL_TEAM] = lists_remove(g_vmstate->lists[L_ORIGINAL_TEAM], object);
}

/** @brief ALTER flag 0x10: ends the object's stun.
 *  @note [asm] DOS 0xa57ad. */
void result_alter_unstun(Object *object)
{
    object->flags.fields.high &= 0x7f;
    if (lists_find_node(g_vmstate->awayTeam, object) != 0 || lists_find_node(g_vmstate->lists[L_STUNNED], object) != 0
        || lists_find_node(g_vmstate->stunnedCrew, object) != 0) {
        if (lists_find_node(g_vmstate->lists[L_ORIGINAL_TEAM], object) == 0) {
            g_vmstate->lists[L_ORIGINAL_TEAM] = lists_append(g_vmstate->lists[L_ORIGINAL_TEAM], object);
        }
    }
    if (object->id < 0x10) {
        g_vmstate->awayTeam = lists_remove(g_vmstate->awayTeam, object);
    } else {
        object_rebuild_presence(object);
    }
}

/** @brief Queues an object to beam (the list at WorldObj +0xb0); a single beam is not supported.
 *  @note [asm] DOS 0xa5883. No caller in the DOS build. */
void result_queue_beam(Object *object, short all)
{
    g_vmstate->beamQueue = lists_append(g_vmstate->beamQueue, object);
    if (!all) {
        trace("Beam Single not supported yet\n");
    } else if (all < 0) {
        all = g_vmstate->world;     /* a dead store in the original */
    }
}

/** @brief Whether (x1, y1) is within `distance` of (x2, y2).
 *  @note [asm] DOS 0xa58e2. */
char result_within_distance(int distance, int x1, int y1, int x2, int y2)
{
    int dx;
    int dy;

    distance *= distance;
    dx = x1 - x2;
    dy = y1 - y2;
    return dx * dx + dy * dy <= distance;
}

/** @brief Tests an entry's condition: the `other` object, the distance to it, who may act, the skill roll, the
 *  DO WHEN / DO UNTIL counter and the four object checks.
 *  @return 0x8000 when the condition passes; otherwise the bit of the test that failed (2 other object, 4 too far,
 *  8 skill, 0x10 object missing, 0x20 other's location, 0x40 position, 0x80 who / away team, 0x100 inventory,
 *  0x200 inactive, 0x400 screen, 0x1000 state, 0x10000 DO WHEN, 0x20000 DO UNTIL, 0x40000 stunned). 0x2000 is added
 *  when the `other` object matched by id.  When the actor is too far it is sent walking and 0x8004 is returned.
 *  @note [asm] DOS 0xa5939.  The `other` location test reads the target only when it was not found (a null
 *  dereference in the original, kept). A check whose screen is -2 (0xfe) passes the whole condition when its object
 *  is inactive. Using a tricorder (other = 0x7001) plays tricordr.rac. */
unsigned result_check_condition(CTX *ctx, Cond *condition)
{
    Object *target;
    Object *who;
    void *crew;
    int i;
    unsigned status;

    target = 0;
    who = 0;
    crew = 0;
    status = 0;
    if (condition->target != -1) {
        if (condition->target == -2) {
            if (ctx->other != -1) {
                trace("> [%lx] RESULT FAIL: Other object (special -2).\n", ctx->my->id);
                status |= 2;
                return status;
            }
        } else if (condition->target != ctx->other) {
            trace("> [%lx] RESULT FAIL: Other object. (a: %x b: %x)\n", ctx->my->id, condition->target, ctx->other);
            status |= 2;
            return status;
        } else {
            status |= 0x2000;
        }
    }
    if (ctx->other != -1) {
        target = object_find(ctx->other);
        if (target == 0) {
            trace("Coudln't find expected target object %lx\n", ctx->other);
            status |= 0x10;
            return status;
        }
    }
    if (condition->how_close_dist != -1) {
        int x;
        int y;

        who = object_find_loaded(ctx->who);
        if (condition->how_close_x != -1) {
            x = condition->how_close_x;
            y = condition->how_close_y;
        } else if (ctx->my->flags.packed & 0x40) {
            x = who->x;
            y = who->y;
        } else {
            x = ctx->my->x;
            y = ctx->my->y;
        }
        if (who != 0) {
            if (!result_within_distance(condition->how_close_dist, x, y, who->x, who->y)) {
                trace("> HowClose failed --- walking.\n");
                status |= 4;
                object_queue_delayed(ctx, 0);
                object_perform_action(0, 4, ctx->who, -1, x, y);
                status |= 0x8000;
                return status;
            }
        } else {
            trace("> HowClose failed - 'who' object not found.\n");
            status |= 4;
            status |= 0x10;
            return status;
        }
    }
    if (condition->other_x != -1) {
        if (target == 0
            && (condition->other_x != target->x || condition->other_y != target->y || condition->other_z != target->z)) {
            trace("> [%lx] RESULT FAIL: Other object loc.\n", ctx->my->id);
            status |= 0x20;
            return status;
        }
    }
    if (condition->who_can != -1) {
        if (condition->who_can != 0x10) {
            if (condition->who_can != ctx->who) {
                trace("> [%lx] RESULT FAIL: Who can.\n", ctx->my->id);
                status |= 0x80;
                return status;
            }
        }
    }
    if (condition->skill_check != -1) {
        int pass;
        signed char need[10];
        signed char have[10];
        int j;

        pass = 1;
        if (who == 0) {
            who = object_find_loaded(ctx->who);
        }
        sprintf((char *)need, "%04x", condition->skill_check);
        sprintf((char *)have, "%04x", who->skills);
        for (j = 0; j < 4; ++j) {
            if (need[j] > have[j]) {
                if (util_random_below(need[j] - have[j]) == 1) {
                    pass = 0;
                    break;
                }
            }
        }
        if (pass == 0) {
            trace("> [%lx] RESULT FAIL: skill level.\n", ctx->my->id);
            status |= 8;
            return status;
        }
    }
    if (condition->counter_mode != -1) {
        trace("> [%lx] RESULT: Counter value %d   ", ctx->my->id, condition->counter);
        ctx->my->dirty |= OBJ_DIRTY_COUNTERS;
        condition->counter_used = 1;
        if (condition->counter_mode == 1) {
            if (condition->counter != 0) {
                trace("[FAIL] (DO WHEN).\n", ctx->my->id);
                status |= 0x10000;
                condition->counter--;
                return status;
            }
            if (condition->counter == 0) {
                condition->counter--;
            }
        }
        if (condition->counter_mode == 0) {
            if (condition->counter <= 0) {
                trace("[FAIL] (DO UNTIL).\n", ctx->my->id);
                status |= 0x20000;
                return status;
            }
            condition->counter--;
        }
    }
    for (i = 0; i < 4; ++i) {
        char checked;
        ConditionCheck *check;
        Object *object;

        checked = 0;
        check = &condition->checks[i];
        if (check->object != -1) {
            if (check->object == 0x10) {
                object = g_vmstate->selected;
            } else {
                object = object_find(check->object);
            }
            if (object == 0) {
                trace("condition object %x not found", check->object);
            } else {
                if (check->state != -1) {
                    checked = 1;
                    if (object->state != check->state) {
                        trace("> FAIL: state %x %x.\n", object->state, check->state);
                        status |= 0x1000;
                        return status;
                    }
                }
                if ((object->flags.packed & 0x20) == 0 ? 1 : 0) {
                    if (check->screen != -1 && check->screen == -2) {
                        return status;
                    }
                    if (!checked) {
                        trace("> [%lx] RESULT FAIL: Obj not active.\n", ctx->my->id);
                        status |= 0x200;
                        return status;
                    }
                } else if (object->id < 0x10) {
                    if (object->phaser != 0 && object->phaser->health <= object->phaser->stun_health) {
                        trace("> [%lx] RESULT FAIL: Obj stunned.\n", ctx->my->id);
                        status |= 0x40000;
                        return status;
                    }
                }
                if (check->status != -1) {
                    checked = 1;
                    if (object->id < 0x10 && check->status) {
                        if (lists_find_node(g_vmstate->awayTeam, object) == 0) {
                            trace("> [%lx] RESULT FAIL: awayteam check.\n", ctx->my->id);
                            status |= 0x80;
                            return status;
                        }
                    } else {
                        int held = object->flags.packed & 0x40;
                        int ok = check->status ? held : (held == 0 ? 1 : 0);

                        if (ok == 0) {
                            trace("> [%lx] RESULT FAIL: inventory check.\n", ctx->my->id);
                            status |= 0x100;
                            return status;
                        }
                    }
                }
                if (check->x != -1) {
                    checked = 1;
                    if (object->x != check->x) {
                        trace("> RESULT FAIL: %x world pos x.\n", object->id);
                        status |= 0x40;
                        return status;
                    }
                    if (object->y != check->y) {
                        trace("> RESULT FAIL: %x world pos y.\n", object->id);
                        status |= 0x40;
                        return status;
                    }
                }
                if (check->universe_x != -1) {
                    checked = 1;
                    if (object->universeX != check->universe_x) {
                        trace("> RESULT FAIL: %x univ pos x.\n", object->id);
                        status |= 0x40;
                        return status;
                    }
                    if (object->universeY != check->universe_y) {
                        trace("> RESULT FAIL: %x univ pos y.\n", object->id);
                        status |= 0x40;
                        return status;
                    }
                    if (object->universeZ != check->universe_z) {
                        trace("> FAIL: %x univ pos z.\n", object->id);
                        status |= 0x40;
                        return status;
                    }
                }
                if (check->screen != -1) {
                    checked = 1;
                    if (object->screen != check->screen) {
                        trace("> [%lx] RESULT FAIL: screen check.\n", ctx->my->id);
                        status |= 0x400;
                        return status;
                    }
                }
                if (!checked) {
                    trace("*****BLANK CONDITION CHECK in %x,\nPUT \"FE\" in screen if test for Inactive", object->id);
                }
            }
        } else if (check->x != -1 && check->y != -1) {
            ListNode *node;
            Object *member;

            if (crew == 0) {
                crew = object_who_can(0x20);
            }
            for (node = (ListNode *)crew; node != 0; node = node->next) {
                member = (Object *)node->data;
                if (member->screen == g_vmstate->screen) {
                    if (check->x == member->x && check->y == member->y) {
                        status |= 0x40;
                        lists_free(crew, 0);
                        return status;
                    }
                }
            }
        }
    }
    if (crew != 0) {
        lists_free(crew, 0);
    }
    if (ctx->other == OBJECT_TRICORDER) {
        if (g_away_tricorder_sound == 0) {
            g_away_tricorder_sound = sound_load_sample("tricordr.rac", 0, 0);
        }
        if (!sound_is_playing(g_away_tricorder_sound)) {
            sound_play(g_away_tricorder_sound, sound_get_volume());
        }
    }
    status |= 0x8000;
    return status;
}

/** The result handlers by Result::type (DOS 0x1683ec). result_ship and result_game have no slot. */
ResultHandler g_result_handlers[] = {
    (ResultHandler)result_alter,        (ResultHandler)result_reaction,     (ResultHandler)result_command,
    (ResultHandler)result_screen,       (ResultHandler)result_path,         (ResultHandler)result_general,
    (ResultHandler)result_conversation, (ResultHandler)result_beamdown,     (ResultHandler)result_trigger,
    (ResultHandler)result_communicate,  (ResultHandler)result_planet,       (ResultHandler)result_choice,
    (ResultHandler)result_encounter
};
