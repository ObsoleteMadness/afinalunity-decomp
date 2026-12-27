/** @file object.h
 *  @brief The object record and the world state block of the script VM (docs/engine/world-database.md).
 *
 *  Hand-maintained.  Layouts are the allocator-tag classes recovered by tools/re/ReconstructClasses.java (sizeof Object = 0x108,
 *  WorldObj = 0xec, equal on DOS and Mac), with types corrected where tools/src/verify_trek.py showed the original code uses a
 *  different width or signedness. */
#ifndef TREK_OBJECT_H
#define TREK_OBJECT_H
#include "regions.h"
#include "types.h"
#include "diff.h"

struct ListNode;
/** Indices into Object::entries (the four entry lists at +0xd8). */
/** The action codes of object_perform_action: the first three run the entry list of that number. */
enum EntryList { ENT_USE = 0, ENT_GET = 1, ENT_LOOK = 2, ENT_TIMER = 3, ACTION_WALK = 4, ACTION_TALK = 5, ACTION_TALK_BATTLE = 6 };

/** Bits of Object::flags. */
#define OBJ_ACTIVE 0x20                /**< it is there: ALTER activates and deactivates it */
#define OBJ_CARRIED 0x40               /**< in the inventory */
#define OBJ_DAMAGED_SCRIPT_RAN 0x80    /**< a ship: its first damage has run its script */
#define OBJ_DESTROYED_SCRIPT_RAN 0x4000 /**< a ship: its end has run its script */
#define OBJ_STUNNED 0x8000             /**< by ALTER; a crew member's stun is in PhaserData */

/** Object ids of the crew. */
enum CrewId {
    CREW_PICARD = 0, CREW_RIKER = 1, CREW_DATA = 2, CREW_TROI = 3, CREW_WORF = 4, CREW_CRUSHER = 5, CREW_LA_FORGE = 6, CREW_CARLSTROM = 7,
    CREW_BUTLER = 8
};
/** Object ids below this are the crew. */
#define CREW_ID_LIMIT 0x10
/** No object has this id.  As a condition's person it means anybody, as its checked object the selected person. */
#define ANYBODY_ID 0x10

/** Object::state of a person who can be shot. */
enum PersonState { PERSON_WELL = 0, PERSON_HURT = 1, PERSON_STUNNED = 2, PERSON_DEAD = 3 };

/** Object::signature: "J!OB" in memory. */
#define OBJECT_SIGNATURE 0x424f214a

/** Bits of Object::dirty. */
enum { OBJ_DIRTY_CORE = 2, OBJ_DIRTY_COUNTERS = 0x20 };

class Sprite;
struct CoreDiff;

/** Phaser reactions loaded from p_<id>.bst. */
struct PhaserData {
    dword id;
    word unused_value;
    signed char max_health;        /**< +0x06 the full strength: compared bytewise with health by object_perform_action [asm] 0xa97f7 */
    signed char health;        /**< +0x07 compared signed with stun_health by result_reaction [asm] */
    byte initial_stun_health;
    signed char stun_health;        /**< +0x09 */
    byte stunned;
    byte damage_max_setting;       /**< +0x0b [inf] from its place in the file; 0 in all 97 files, only saved and loaded */
    signed char gtp_max_setting;        /**< +0x0c signed [asm] 0xa9576 */
    signed char damage_min_setting, gtp_min_setting;   /**< +0x0d signed [asm] 0xa95c3, 0xa96a4 */
    byte _pad0f;
    ListNode *entries[3];
    dword last_heal_time, last_recovery_time;
    int dirty;
};

union ObjectFlags {
    dword packed;
    struct {
        LOW_FIRST(LOW_FIRST(byte low, byte high), short _pad06)
    } fields;
};

struct Point16;

/** A point of the galaxy map (sector coordinates 0..0x9f). */
struct GalaxyPoint {
    int x, y, z;
};

/** A move of an object across the galaxy map, in a straight line (on the list g_galaxy_moves). */
struct GalaxyMove {
    int id;                   /**< +0x00 the object */
    int start;                /**< +0x04 the clock when it started */
    int duration;             /**< +0x08 clock units */
    GalaxyPoint from;         /**< +0x0c */
    GalaxyPoint to;           /**< +0x18 */
};

/** One object of the world database (loaded from o_<id>.bst).  [dec] 0x108 bytes.
 *  Not part of a virtual class hierarchy: it has no vtable pointer (the id is at +0x00), both of its allocations have this one
 *  size, it is made with mem_alloc and not with `new`, and the newobj modules' only two indirect calls go through tables
 *  indexed by result and trigger type (DOS 0x1683ec, 0x168420) [asm].  A non-virtual base class would leave no trace. */
struct Object {
    int   id;                 /**< +0x00 signed: compared with `jl` against 0x10 in object_record_diffs [asm] */
    ObjectFlags flags;        /**< +0x04 */
    signed char state;        /**< +0x08 order number of a result, when this record is a result entry; for an object, its phaser state (1 hit, 2 stunned, 3 dead); for a ship in a battle, 1 + its alert level; [asm] 0xab389 */
    byte  _pad09;
    short layer;               /**< +0x0a */
    short anim;               /**< +0x0c */
    short spriteId;           /**< +0x0e */
    int   x, y, z;            /**< +0x10 screen position */
    GalaxyPoint universe;     /**< +0x1c galaxy position */
    int   unused_value_a, unused_value_b;         /**< +0x28 */
    signed char screen;       /**< +0x30 signed: loaded `mov r,[p+0x2d]; sar r,24` by object_rebuild_presence [asm] */
    signed char exitCursor;         /**< +0x31 exit cursor number [inf] 0x37b64 */
    union {
        signed char exitFlags;     /**< +0x32 >0: an exit */
        struct { BITS_1(unsigned char, walkable : 1, : 7) } exit_bits;   /**< the WALK verb can use it [inf] 0x37b64 */
    };
    byte _pad33;
    int   voiceId, voiceGroup;         /**< +0x34 */
    short voiceSubgroup, width, height, _pad42;       /**< +0x3c */
    PhaserData *phaser;       /**< +0x44 */
    char  name[20];           /**< +0x48 */
    char  talk[100];          /**< +0x5c */
#define TALK_LAST 98                    /**< the last character of talk before the ending zero */
    byte  unused_exit_byte_a, unused_exit_byte_b, _padc2[2];
    dword region;             /**< +0xc4 */
    char  unused_byte;               /**< +0xc8 */
    signed char walkType;     /**< +0xc9 signed: loaded `mov r,[p+0xc6]; sar r,24` [asm] */
    byte  _padca[2];
    dword transition;         /**< +0xcc */
    short skills;             /**< +0xd0 */
    short timer;              /**< +0xd2 */
    ListNode *descriptions;       /**< +0xd4 */
    ListNode *entries[4];         /**< +0xd8 the USE, GET, LOOK and TIMER entry lists (EntryList) */
    Sprite *sprite;             /**< +0xe8 */
    int   spriteKind;         /**< +0xec 0 = window sprite, 1 = game sprite, -1 = none */
    short unused_short;               /**< +0xf0 */
    byte  _padf2[2];
    dword signature;         /**< +0xf4 */
    dword abilities;          /**< +0xf8 what a crew member can do, tested by object_who_can (bits 0x100..0x100000) */
    dword unused_zero;
    int   timerDeadline;      /**< +0x100 */
    int   dirty;              /**< +0x104 OBJ_DIRTY_* bits: a 4-byte word, cleared with `mov dword ptr [..+0x104],0` [asm] */

    /* methods: the original passes `this` as `mov eax,[ebp+..]; push eax`, the member-call pattern (see tools/src/verify_trek.py) */
    void diff_record_created();    /**< DOS 0xac773: a creation record: looks and place */
    void diff_record_core();       /**< DOS 0xac8ab: a core record: the full state */
    void diff_apply_core();       /**< DOS 0xacb8c */
    void diff_load_person(const CoreDiff *diff); /**< DOS 0xaf53a: a member of the team, from a saved game */
    void diff_apply_looks();     /**< DOS 0xacdde: restores looks, place, timer and phaser state */
    void diff_record_phaser();     /**< DOS 0xaced6 */
    void save_counters();          /**< DOS 0xac2ed, object_save_counters */
    void restore_counters();       /**< DOS 0xac492, object_restore_counters */
    void apply_diffs();            /**< DOS 0xabe0c, object_apply_diffs */
    void record_diffs();           /**< DOS 0xabe6a, object_record_diffs */
    void unload();                 /**< DOS 0xa8ae4, object_unload */
    void rebuild_presence();   /**< DOS 0xa7eac: Brings an object's presence on the current screen up to date after a change: the... */
    void queue_op(int op);   /**< DOS 0xaa4bf: Runs or drops queued actions (QueueOp). A delayed action that returns bit 4 drops the... */
    char test_flag(dword mask);   /**< DOS 0xab186: Tests an object's flags against `mask`. */
    void phaser_hit(int effect, int damage);   /**< DOS 0xab389: Applies a phaser hit of `damage` to an object's phaser data and runs its reaction: the... */
    void fire_phaser(Object *target);   /**< DOS 0xab55e: A crew member (or another object) fires a phaser at `target`: turns the shooter... */
    void alter_get();   /**< DOS 0xa5193: ALTER flag 8: the object goes into the inventory. */
    void alter_drop();   /**< DOS 0xa5235: ALTER flag 4: the object leaves the inventory onto the current screen. */
    void rejoin_team(int stand);   /**< DOS 0xa52f8: Puts a crew member back on their feet in the away team (after a stun wears off or a... */
    void fall_stunned();   /**< DOS 0xa5415: A crew member falls stunned: leaves the away team for the stunned crew. */
    void alter_activate();   /**< DOS 0xa5546: ALTER flag 0x100: activates the object. */
    void alter_deactivate();   /**< DOS 0xa557d: ALTER flag 0x80: deactivates the object and takes it off the timed, action and... */
    void alter_walk_unsupported();   /**< DOS 0xa56a3: ALTER flag 2: not supported in the original. */
    void stop_walking();   /**< DOS 0xa56c2: ALTER flag 0x40: stops the object's walk. */
    void alter_rejoin_or_stun();   /**< DOS 0xa570c: ALTER flag 0x20: puts a crew member back into the away team; sets the stunned flag of anything else. */
    void alter_leave_or_unstun();   /**< DOS 0xa57ad: ALTER flag 0x10: takes a crew member out of the away team (L_ORIGINAL_TEAM keeps them); clears the stunned flag of anything else. */
    void queue_beam(short all);   /**< DOS 0xa5883: Queues an object to beam (the list at WorldObj +0xb0); a single beam is not supported. */
    void diff_apply_phaser();   /**< DOS 0xad042: Restores an object's saved phaser reactions and rebases their timers. */
    void diff_record_screen_move(int screen);   /**< DOS 0xad301: Records an object's new screen, or removes a diff when it returns. */
    void diff_store_person(CoreDiff *record);   /**< DOS 0xaf2cd: Builds the core record to save for a member of a crew list. */
    void show_line(char *text, char *voice);   /**< DOS 0xafc64: Display a speech bubble for an object if it is visible (flag 0x20) and text is non-null. */
    int walk_to(Point16 *destination, void *done);   /**< DOS 0x3c405: Finds a path for a crew member and starts the walk. */
    void describe_use(Object *target);   /**< DOS 0x378c4: Puts "Use tricorder on door" into the status buffer. An object can bring its own... */
};

/** Indices into WorldObj::lists (object lists from +0x80). */
enum WorldList {
    L_INVENTORY = 0, L_SHIP_INVENTORY = 1, L_ACTION_SQUARES = 2, L_STUNNED = 3,
    L_ON_SCREEN = 4, L_SHIP_VOICED = 5, L_NEVER_FILLED = 6, L_SPRITES = 7, L_SCALED = 8,
    L_ORIGINAL_TEAM = 9, L_TIMED = 10, L_UNUSED_AC = 11
};

/** An action that waits to be run on an object (g_action_queue, g_delayed_actions). */
struct DelayedAction {
    byte kind;
    byte _pad01[3];
    Object *object;
    dword parameters[4];
};

/** The VM's world state block (DOS global 0x2115xx, `g_vmstate`).  [dec] 0xec bytes. */
struct WorldObj {
    byte    leaving_screen;            /**< +0x00 a script has sent the crew to another screen: talk and actions stop until it is loaded [dec] */
    byte    _pad01[3];
    dword   teamLeadId;       /**< +0x04 */
    dword   selectedId;       /**< +0x08 */
    Object *teamLead;         /**< +0x0c */
    Object *selected;         /**< +0x10 */
    void   *phaser_map;       /**< +0x14 */
    int     phaserSetting;         /**< +0x18 signed: compared with `jg`/`jge` against the phaser data by object_perform_action [asm] */
    int     unused_phaser_value;
    int     screen, world, nextEntrance, entrance;   /**< +0x20 */
    int     beamScreen, beamWorld, beamEntrance;   /**< +0x30 */
    ScreenStartup startup;    /**< +0x3c the current screen's startup, copied by load_screen (DOS 0xa139a) */
    byte    unused_kind;
    byte    _pad61[3];
    dword   unused_id;
    dword   unused_ids[3];
    ListNode *crewAboard;       /**< +0x74 */
    ListNode *stunnedCrew;      /**< +0x78 */
    ListNode *awayTeam;         /**< +0x7c */
    ListNode *lists[12];        /**< +0x80 object lists (WorldList) */
    ListNode *beamQueue;
    ListNode *unused_list;
    DelayedAction unused_action;   /**< +0xb8 cleared, saved and loaded, never run */
    WorldEntrances *screens;  /**< +0xd0 the entrances of the world's screens */
    ScreenRegions *screenData;   /**< +0xd4 current screen's region table (resource) */
    ListNode *regionList;       /**< +0xd8 list of visited-screen region flag blocks */
    void   *advice;           /**< +0xdc the world's advice texts (w%03da000.dat), worlds 1-9 only */
    int     adviceLength;     /**< +0xe0 */
    dword   hintLevel;
    ListNode *textLog;          /**< +0xe8 */
};

extern WorldObj *g_vmstate;
Object *object_find(int id);
Object *object_load(int id);
typedef char check_sizeof_Object[DOS_SIZE(Object, 0x108) ? 1 : -1];
typedef char check_sizeof_PhaserData[DOS_SIZE(PhaserData, 0x28) ? 1 : -1];
typedef char check_sizeof_WorldObj[DOS_SIZE(WorldObj, 0xec) ? 1 : -1];

/* functions of object */
class CTX;
char *object_alert_add(int owner, int value);
void object_alert_free(int owner);
bool object_any_has_flags(dword mask);
Object *object_create(int id);
void object_crew_hit_effect(Sprite *sprite, int crew, int effect);
void object_debug_message(char *text, char wait);
void object_empty_stub(void);
Object *object_find_action_square(int region);
Object *object_find_loaded(int id);
int object_first_crew(ListNode *team);
char object_has_flags(int id, dword mask);
bool object_is_required(int id);
void object_move_in_galaxy(void);
unsigned object_perform_action(Object *object, char action, int who, unsigned other, unsigned x, int y);
void object_queue_delayed(CTX *ctx, int queue);
char object_queue_nonempty(void);
void object_save_all_diffs(void);
void object_talk_fallback(int speaker, Object *object);
int object_test_flags(int id, dword mask);
void object_timer_tick(void);
void object_unload_all(void);
void object_walk_done(void *walker);
ListNode *object_who_can(dword ability);
void vmstate_create(void);
void vmstate_free(void);
#endif
