/** @file object_codes.h
 *  @brief Named values of the object code: kinds of object, who a script means, special animations and the marks of a saved game. */
#ifndef TREK_OBJECT_CODES_H
#define TREK_OBJECT_CODES_H

/** The world of an object id: its high word. */
#define OBJECT_WORLD(id) ((id) >> 16)

/** The crew's hand-held items (names of the objects in w0070obj.bst) [data]. */
enum { OBJECT_MEDICAL_TRICORDER = 0x7000, OBJECT_TRICORDER = 0x7001, OBJECT_COMMUNICATOR = 0x7002, OBJECT_PHASER = 0x7003, OBJECT_MEDICAL_KIT = 0x7004 };

/** Objects of the ship's world 0x5f that the engine knows (names in w5f*obj.bst) [data]. */
enum {
    OBJECT_ENTERPRISE = 0x5f0100,  /**< its universe position is the ship's */
    OBJECT_STARFLEET = 0x5f0106,   /**< "Admiral Reddreck" */
    OBJECT_TBAK = 0x5f0401, OBJECT_DID_ROMULAN_INVASION = 0x5f0605, OBJECT_DID_CHODAK_INVASION = 0x5f0606
};

/** Which list a saved object belongs to (SavedListNode records of the world state block). */
enum SavedList {
    SAVED_CREW_ABOARD = 0, SAVED_INVENTORY = 3, SAVED_SHIP_INVENTORY = 4, SAVED_ACTION_SQUARES = 5, SAVED_STUNNED = 6, SAVED_ON_SCREEN = 7,
    SAVED_SHIP_VOICED = 8, SAVED_NEVER_FILLED = 9, SAVED_SPRITES = 10, SAVED_SCALED = 11, SAVED_TIMED = 13, SAVED_UNUSED_AC = 14,
    SAVED_BEAM_QUEUE = 15, SAVED_UNUSED_LIST = 16, SAVED_LISTS_END = 17
};

/** World numbers (WorldObj::world, the w in w_<n> files) [data]. */
enum World {
    WORLD_NONE = 0,                /**< the bridge, before a mission */
    WORLD_ALLANOR = 2, WORLD_MORASSIA = 3, WORLD_MERTENS = 4, WORLD_FRIGIS = 5, WORLD_UNITY_DEVICE = 6, WORLD_HORST_III = 7,
    WORLD_FRIGIS_2 = 8,
    LAST_AWAY_WORLD = 9, WORLD_COMBAT = 0x10, WORLD_ENTERPRISE = 0x5f
};

/** Operations of Object::queue_op. */
enum QueueOp {
    QUEUE_RUN_DELAYED = 0,         /**< run the delayed actions whose actor is the object */
    QUEUE_RUN = 1,                 /**< run and empty the object queue */
    QUEUE_FLUSH = 2,               /**< drop the delayed actions whose actor is the object (and stand its sprite) */
    QUEUE_CLEAR = 3                /**< drop every queued action */
};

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
enum WalkDirection {
    WALK_AWAY = 0, WALK_AWAY_RIGHT = 2, WALK_TO_RIGHT = 3, WALK_NEAR_RIGHT = 5, WALK_TO_VIEWER = 6, WALK_NEAR_LEFT = 7,
    WALK_TO_LEFT = 9, WALK_AWAY_LEFT = 10
};

#define NO_SCREEN 0xff                  /**< Object::screen of a person who is not on a screen (byte) */
#define SPRITE_FROM_ANIM -2             /**< Object::spriteId: no picture of its own [inf] */
#define ANY_SCREEN -2                   /**< a script's screen number: whatever the screen is [inf] */
#define DYNAMIC_TRIGGER_ID 0x60ffff     /**< the id of a trigger that the game itself makes */

#define ANIM_SETS_SPRITE 31000          /**< an ALTER animation from here on is a new sprite number */
#define ANIM_NEGATIVE_FROM 29000        /**< from here on a script means a negative animation: 30000 is subtracted */
#define ANIM_NEGATIVE_BIAS 30000
#define ANIM_GET_UP_A 0x39              /**< getting up after a stun: two animations, for the two ways to lie */
#define ANIM_GET_UP_B 0x3a
#define ANIM_FIRST_LYING_B 0x42
#define ANIM_HIT 0x3c                   /**< plus the direction of the hit: falls down stunned */
#define ANIM_LAST_LYING 0x46

/* The marks between the parts of a saved game. */
#define SAVE_MARK_CHANGES 0x01010101    /**< the changed objects */
#define SAVE_MARK_WORLD 0x10101010      /**< the state of the world */
#define SAVE_MARK_CREW 0x02020202       /**< the away team, the stunned crew and the original team */
#define SAVE_MARK_LISTS 0x20202020      /**< the object lists */

#define END_OF_TEXT_FILE 0x1a           /**< Ctrl-Z ends a DOS text file */
/** Voice groups that are not a world: how a conversation line says what its voice is. */
enum { VOICE_TURN_RIGHT = 0xfb, VOICE_TURN_LEFT = 0xfc, VOICE_ESCAPE = 0xfd, VOICE_CONVERSATION = 0xfe };
#endif
