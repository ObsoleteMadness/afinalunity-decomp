/** @file object_codes.h
 *  @brief Named values of the object code: kinds of object, who a script means, special animations and the marks of a saved game. */
#ifndef TREK_OBJECT_CODES_H
#define TREK_OBJECT_CODES_H

/** Object::walkType: what an object is to somebody who walks. */
enum WalkType { WALK_NONE = 0, WALK_PERSON = 1, WALK_HOT_SPOT = 2, WALK_ACTION_SQUARE = 3 };

/** Object::spriteKind: what Object::sprite points to. */
enum ObjectSpriteKind { NO_SPRITE = -1, WINDOW_SPRITE = 0, GAME_SPRITE = 1 };

#define ACTOR_ID 0x20                   /**< the target of a COMMAND result: whoever did the action (0x10: ANYBODY_ID, the selected person) */
#define GALAXY_EDGE 0x9f                /**< the galaxy map is 160 light years to a side */

/** The states of a line of a conversation (converse_apply_change_act). */
enum { RESPONSE_SET = 1, RESPONSE_ENABLED = 2, RESPONSE_DISABLED = 3, RESPONSE_LOCKED = 4 };

/** The directions of a walk, as on a clock face; a step uses the animation of its direction (SpriteWaypoint::direction).
 *  [data: the transporter pads' paths, awaycurs_find_path ends every path with 6] */
enum WalkDirection { WALK_TO_RIGHT = 3, WALK_TO_VIEWER = 6, WALK_TO_LEFT = 9 };

#define NO_SCREEN 0xff                  /**< Object::screen of a person who is not on a screen (byte) */
#define SPRITE_FROM_ANIM -2             /**< Object::spriteId: no picture of its own [inf] */
#define ANY_SCREEN -2                   /**< a script's screen number: whatever the screen is [inf] */
#define DYNAMIC_TRIGGER_ID 0x60ffff     /**< the id of a trigger that the game itself makes */

#define ANIM_SETS_SPRITE 31000          /**< an ALTER animation from here on is a new sprite number */
#define ANIM_GET_UP_A 0x39              /**< getting up after a stun: two animations, for the two ways to lie */
#define ANIM_GET_UP_B 0x3a
#define ANIM_FIRST_LYING_B 0x42

/* The marks between the parts of a saved game. */
#define SAVE_MARK_CHANGES 0x01010101    /**< the changed objects */
#define SAVE_MARK_WORLD 0x10101010      /**< the state of the world */
#define SAVE_MARK_CREW 0x02020202       /**< the away team, the stunned crew and the original team */
#define SAVE_MARK_LISTS 0x20202020      /**< the object lists */

#define END_OF_TEXT_FILE 0x1a           /**< Ctrl-Z ends a DOS text file */
/** Voice groups that are not a world: how a conversation line says what its voice is. */
enum { VOICE_TURN_RIGHT = 0xfb, VOICE_TURN_LEFT = 0xfc, VOICE_ESCAPE = 0xfd, VOICE_CONVERSATION = 0xfe };
#endif
