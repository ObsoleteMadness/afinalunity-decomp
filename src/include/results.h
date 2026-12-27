/** @file results.h
 *  @brief The script records of an object: entries, conditions and results, as newobj/loader.cpp loads them from o_<id>.bst
 *  and p_<id>.bst and newobj/result.cpp runs them (docs/engine/script-vm.md).
 *
 *  The class names are the original allocator tags (`cond`, `alterR`, `reactR`, ... `MajorOrd`); the sizes are the
 *  allocation sizes [asm]. Field names follow ScummVM's readers (engines/unity/object.cpp) where it names them.
 *  Object ids are the packed `id | screen << 8 | world << 16` of Object::id; -1 means none. */
#ifndef TREK_RESULTS_H
#define TREK_RESULTS_H
#define DAMAGE_REVIVES 0x7f             /**< ReactR::damage_amount: a stunned crew member wakes up */
#include "result_status.h"
#include "types.h"
#include "diff.h"
#include "script_context.h"

/** ShipR::kind. */
enum ShipResultKind { SHIP_RESULT_MOVIE = 0, SHIP_RESULT_COMPUTER = 1 };

/** How a GENERAL result acts: its number / 1000. */
enum GeneralAction {
    GENERAL_UNLOCK_WARP_MOVIE = 1, GENERAL_MARK_BODY = 2, GENERAL_WAIT = 3, GENERAL_RESTART_TIMERS = 4, GENERAL_REPAIR_SHIP = 7,
    GENERAL_RECORD_READING = 8, GENERAL_HIDE_ENTRY = 9, GENERAL_SHOW_ENTRY = 10
};

struct ListNode;

/** The 0x14 bytes every loaded condition and result starts with. */
struct Result {
    int object;                  /**< +0x00 the owning object; the top byte is ScummVM's counter1 */
    dword untouched_after_object;   /**< +0x04 */
    signed char counter2;        /**< +0x08 */
    byte counter3;
    signed char counter4;        /**< +0x0a the order the results of an entry run in */
    signed char type;            /**< +0x0b RESULT_*; result_run_list rejects types outside 0..12 */
    byte stop_here;              /**< +0x0c */
    byte _pad0d;
    word response_counter;       /**< +0x0e */
    word state_counter;          /**< +0x10 */
    byte _pad12[2];
};

/** Result::type. */
enum ResultType {
    RESULT_ALTER = 0, RESULT_REACTION = 1, RESULT_COMMAND = 2, RESULT_SCREEN = 3, RESULT_PATH = 4,
    RESULT_GENERAL = 5, RESULT_CONVERSATION = 6, RESULT_BEAMDOWN = 7, RESULT_TRIGGER = 8,
    RESULT_COMMUNICATE = 9, RESULT_PLANET = 10, RESULT_CHOICE = 11, RESULT_ENCOUNTER = 12
};

/** One of the four object checks of a condition. */
struct ConditionCheck {
    int object;
    int x, y, z;
    int universe_x, universe_y, universe_z;
    signed char screen;          /**< +0x1c -1 = any; -2 (0xfe) = pass when the object is inactive */
    signed char status;          /**< +0x1d -1 = any; else 1 = held/in the away team, 0 = not held */
    byte _pad[2];
    int state;                   /**< +0x20 -1 = any */
};

/** A loaded condition (allocator tag `cond`).  result_check_condition (DOS 0xa5939) reads every field [asm]. */
struct Cond : Result {
    byte _pad14[4];
    int other;                   /**< +0x18 the second object of "use X on Y" that the action needs; -1 = any, -2 = none */
    int who_can;                 /**< +0x1c the crew member who may act; -1 / 0x10 = anyone */
    ConditionCheck checks[4];    /**< +0x20 */
    int other_x, other_y, other_z; /**< +0xb0 where the `other` object must be; -1 = anywhere */
    int how_close_x, how_close_y, how_close_z; /**< +0xbc */
    short how_close_dist;        /**< +0xc8 -1 = no distance test */
    short skill_check;           /**< +0xca four hex skill digits; -1 = none */
    short counter;               /**< +0xcc */
    signed char counter_mode;    /**< +0xce 1 = DO WHEN (runs when the counter reaches 0), 0 = DO UNTIL, -1 = none */
    byte counter_used;           /**< +0xcf set once the counter has been tested */
};

/** The flags word and timer of an ALTER result.  result_alter tests the flag bits on the whole dword (`test byte` at
 *  +0x18/+0x19), as Object::flags is tested through ObjectFlags::packed. */
union AlterFlags {
    dword packed;
    struct {
        LOW_FIRST(word bits, short timer)    /**< +0x18 ALTER_*; +0x1a seconds: 0 stops the object's timer, -1 = unchanged */
    } fields;
};

/** ALTER: changes an object's position, state, animation, name or hail (allocator tag `alterR`). */
struct AlterR : Result {
    int target;                  /**< +0x14 0x10 = the object running the script */
    AlterFlags flags;            /**< +0x18 ALTER_* bits and the timer */
    short anim;                  /**< +0x1c >= 31000: a new sprite id + 31000; 29000..30999: an animation + 30000 */
    signed char state;           /**< +0x1e -1 = unchanged */
    byte play_description;       /**< +0x1f runs the object's TALK fallback */
    int x, y, z;                 /**< +0x20 -1 = unchanged; z is also the sprite depth */
    GalaxyPoint universe;        /**< +0x2c the galaxy position the object moves to */
    char name[20];               /**< +0x38 */
    char hail[100];              /**< +0x4c the new talk string; "1..." speaks it now instead */
    signed char entry_list;      /**< +0xb0 EntryList of the entry whose condition changes */
    signed char entry_id;        /**< +0xb1 MajorOrd::id */
    signed char entry_value;     /**< +0xb2 */
    byte _padb3;
    short entry_change;          /**< +0xb4 -1 = no entry change */
    word _padb6;
    int voice_id, voice_group;   /**< +0xb8 */
    short voice_subgroup;        /**< +0xc0 */
    signed char exit_cursor, exit_flags; /**< +0xc2 copied to Object +0x31 and +0x32 */
};

/** AlterR::flags. */
enum {
    ALTER_USE_SELECTED = 1, ALTER_WALK = 2, ALTER_DROP = 4, ALTER_GET = 8, ALTER_LEAVE_OR_UNSTUN = 0x10, ALTER_REJOIN_OR_STUN = 0x20,
    ALTER_STOP_WALKING = 0x40, ALTER_DEACTIVATE = 0x80, ALTER_ACTIVATE = 0x100
};

/** REACTION: beams, moves, stuns, kills or shoots objects (allocator tag `reactR`). */
struct ReactR : Result {
    int target;                  /**< +0x14 the object for REACT_TARGET */
    short dest_world;            /**< +0x18 -1 = this world; 0 beams up to the ship */
    short dest_screen;           /**< +0x1a */
    short dest_entrance;         /**< +0x1c */
    short _pad1e;
    int dest_x, dest_y, dest_z; /**< +0x20 the position for REACT_MOVE */
    signed char target_type;     /**< +0x2c ReactTarget */
    byte action_type;            /**< +0x2d ReactAction, when damage_amount is 0 */
    signed char damage_amount;   /**< +0x2e phaser damage; DAMAGE_REVIVES revives a stunned crew member */
    signed char effect;          /**< +0x2f shows the phaser or transporter effect */
};

/** ReactR::target_type. */
enum ReactTarget { REACT_WHO = 1, REACT_AWAY_TEAM = 3, REACT_TARGET = 6, REACT_RANDOM_MEMBER = 7 };

/** ReactR::action_type. */
enum ReactAction { REACT_STUN = 0, REACT_KILL = 1, REACT_MOVE = 2, REACT_BEAM = 3 };

/** COMMAND: makes objects walk, use, get or look (allocator tag `commandR`). */
struct CommandR : Result {
    int target[3];               /**< +0x14 */
    word target_x, target_y;     /**< +0x20 */
    byte command;                /**< +0x24 the file's command 2..6 as 2, 1, 4, 5, 0 */
    byte _pad25[3];
};

/** SCREEN: changes the world, screen or entrance, the advice, and a screen's startup (allocator tag `screenR`). */
struct ScreenR : Result {
    short new_world;             /**< +0x14 -1 = unchanged */
    signed char new_screen;      /**< +0x16 -1 = unchanged; -2 also skips awayteam_set_combadge_state(0, 1) */
    union {
        signed char new_entrance;  /**< +0x17 -1 for none */
        struct { BITS_2(unsigned char, place : 6, gather_first : 1, : 1) } entrance_bits;   /**< gather_first: the away team gathers at the lead first */
    };
    signed char advice_screen;   /**< +0x18 the screen whose startup advice changes, -1 = a temporary change */
    byte _pad19;
    short new_advice_id;         /**< +0x1a */
    ScreenStartup startup;       /**< +0x1c recorded as is when its screen is not -1 */
    signed char changed_no_walking;      /**< +0x40 ScreenStartup::no_walking of changed_screen */
    byte _pad41;
    short changed_screen;        /**< +0x42 the screen whose startup arguments 0x20..0x22 change, -1 = none */
    signed char changed_can_call_ship;      /**< +0x44 */
    signed char changed_events_hidden;      /**< +0x45 */
    short new_advice_timer;      /**< +0x46 -1 = unchanged */
};

struct PathStep {
    dword x, y;
    word direction, unused_direction, region, scale;   /**< direction and unused_direction are 0xffff in every file [data] */
};

/** PATH (allocator tag `pathR`). Not derived from Result: its region lists start at +0x13, inside the common
 *  header's padding, so the header is spelled out. */
struct PathR {
    int object;                  /**< +0x00 */
    dword untouched_after_object;   /**< +0x04 */
    signed char counter2;        /**< +0x08 */
    byte counter3;
    signed char counter4;        /**< +0x0a */
    byte type;                   /**< +0x0b RESULT_PATH */
    byte stop_here;              /**< +0x0c */
    byte _pad0d;
    word response_counter;       /**< +0x0e */
    word state_counter;          /**< +0x10 */
    byte _pad12;
    signed char enable[4];       /**< +0x13 walk regions to enable, -1 = none */
    signed char disable[4];      /**< +0x17 walk regions to disable */
    byte _pad1b;
    PathStep steps[16];          /**< +0x1c ends at a step that starts with -1 */
};

/** GENERAL: movies and other one-off actions (allocator tag `generalR`). */
struct GeneralR : Result {
    short movie_id;              /**< +0x14 -1 = none */
    short sound_id;              /**< +0x16 */
    signed char option_flag;      /**< +0x18 normalised to 0/1 when set */
    byte _pad19;
    short misc;                  /**< +0x1a type * 1000 + index */
};

/** CONVERSATION: changes the state of a response of a conversation (allocator tag `convR`). */
struct ConvR : Result {
    short world_id, conversation_id, situation, response; /**< +0x14 world -1 = the current world */
    signed char new_state;       /**< +0x1c RESPONSE_SET ... RESPONSE_LOCKED */
    byte _pad1d[3];
};

/** BEAMDOWN (allocator tag `beamR`). */
struct BeamR : Result {
    short world_id;              /**< +0x14 0 = clear the beam-down point, -1 = unchanged */
    byte untouched_after_world_id[0x10];   /**< +0x16 */
    short screen_id;             /**< +0x26 */
    byte untouched_after_screen_id[0x30];   /**< +0x28 */
};

/** TRIGGER: enables or disables a trigger (allocator tag `triggerR`). */
struct TriggerR : Result {
    int trigger_id;              /**< +0x14 */
    byte enable_trigger, _pad19[3]; /**< +0x18 */
};

/** COMMUNICATE: hails or talks to an object (allocator tag `commR`). */
struct CommR : Result {
    int target;                  /**< +0x14 */
    short conversation_id, situation_id; /**< +0x18 */
    signed char hail_type;       /**< +0x1c -1, 7 and 8 take the conversation from the record */
    byte _pad1d[3];
};

/** CHOICE: a question with two answers, each with its own result list (allocator tag `choiceR`). */
struct ChoiceR : Result {
    short x, y;    /**< +0x14 */
    char question[100];          /**< +0x18 */
    char choice[2][16];          /**< +0x7c */
    int target;                  /**< +0x9c */
    ListNode *branches[2];           /**< +0xa0 the result lists of the two answers */
    byte untouched_after_branches[4];   /**< +0xa8 */
};

/** PLANET (allocator tag `planetR`). */
struct PlanetR : Result {
    int unused_value_a, unused_value_b, unused_value_c; /**< +0x14 */
    byte unused_byte, _pad21[3];
};

/** A ship result (DOS 0xa4f28; no loader or dispatch entry reaches it). */
struct ShipR : Result {
    unsigned kind;               /**< +0x14 ShipResultKind */
    int movie_id;                /**< +0x18 */
};

/** The speech of a description line, passed through to talk_dispatch_line. */
struct SpeechRef {
    int voice_id;           /**< +0x00 -1 = none; the three go to talk_dispatch_line */
    int voice_group;           /**< +0x04 */
    short voice_subgroup;         /**< +0x08 */
    byte _pad0a[2];
};

enum { CREW_SPEAKERS = 15 };

/** An entry of Object::descriptions (allocator tag `desc`): the line an object's description gives when one of up to 15 crew members looks. */
struct ObjectDescription {
    byte speakers[CREW_SPEAKERS]; /**< +0x00 the crew members who say this line */
    char text[0x96];             /**< +0x0f */
    byte _pada5[3];
    SpeechRef speech;            /**< +0xa8 */
};

/** One entry of an object's USE/GET/LOOK/TIMER lists: a condition and the results it runs (allocator tag `MajorOrd`). */
class MajorOrd {
public:
    Cond *condition;             /**< +0x00 */
    ListNode *results;               /**< +0x04 list of Result*, sorted by Result::counter4 */
    byte untouched_after_results[4];   /**< +0x08 */
    int id;                      /**< +0x0c the entry an ALTER result's entry change names */
    byte untouched_after_id[8];   /**< +0x10 */
    void loader_read_entry(char **cursor);
};

struct Object;

typedef char check_sizeof_Result[sizeof(Result) == 0x14 ? 1 : -1];
typedef char check_sizeof_Cond[sizeof(Cond) == 0xd0 ? 1 : -1];
typedef char check_sizeof_AlterR[sizeof(AlterR) == 0xc4 ? 1 : -1];
typedef char check_sizeof_ReactR[sizeof(ReactR) == 0x30 ? 1 : -1];
typedef char check_sizeof_CommandR[sizeof(CommandR) == 0x28 ? 1 : -1];
typedef char check_sizeof_ScreenR[sizeof(ScreenR) == 0x48 ? 1 : -1];
typedef char check_sizeof_PathR[sizeof(PathR) == 0x11c ? 1 : -1];
typedef char check_sizeof_GeneralR[sizeof(GeneralR) == 0x1c ? 1 : -1];
typedef char check_sizeof_ConvR[sizeof(ConvR) == 0x20 ? 1 : -1];
typedef char check_sizeof_BeamR[sizeof(BeamR) == 0x58 ? 1 : -1];
typedef char check_sizeof_TriggerR[sizeof(TriggerR) == 0x1c ? 1 : -1];
typedef char check_sizeof_CommR[sizeof(CommR) == 0x20 ? 1 : -1];
typedef char check_sizeof_ChoiceR[DOS_SIZE(ChoiceR, 0xac) ? 1 : -1];
typedef char check_sizeof_PlanetR[sizeof(PlanetR) == 0x24 ? 1 : -1];
typedef char check_sizeof_ObjectDescription[sizeof(ObjectDescription) == 0xb4 ? 1 : -1];
typedef char check_sizeof_MajorOrd[DOS_SIZE(MajorOrd, 0x18) ? 1 : -1];

#endif
