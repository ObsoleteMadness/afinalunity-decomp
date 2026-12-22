/** @file loader.cpp
 *  @brief Reads object (o_<id>.bst) and phaser (p_<id>.bst, phaser.map) resources into the script VM's records.
 *
 *  Original source file `..\newobj\loader.cpp` (the paths and line numbers of its allocations and fatal errors
 *  survive in the DOS build). It is built without optimisation: every function keeps a frame and reloads each
 *  variable from memory, so this file follows the original statement for statement.
 *
 *  An object file is a run of tagged records `{short tag; short size; byte data[size]}`. The packed file records
 *  are declared below with `#pragma pack(1)`; the loaded records (the allocator tags `cond`, `alterR`, `reactR`,
 *  ...) keep the game's natural alignment. Field names follow ScummVM's readers (vendor/unity/object.cpp).
 *
 *  The resources are little-endian on both platforms. The DOS build reads the fields in place; the Mac build
 *  swaps them (LE16/LE32 below), which is the only platform difference in this file. */
#include "platform.h"
#include "diff.h"
#include "loader.h"
#include "lists.h"
#include "object.h"
#include "trace.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

class SCRIPT;
undefined4 resmgr_load(undefined4 name, SCRIPT *info);
void resmgr_free(void *data);
extern "C" void *mem_alloc(unsigned bytes, const char *tag, const char *file, int line);

#if defined(PLATFORM_MAC)
void mac_fatal_error(int code, char *message);
#define loader_fatal(message, line) mac_fatal_error(1, (message))
#define loader_alloc(bytes, tag, dos_line, mac_line) mem_alloc((bytes), (tag), "loader.cpp", (mac_line))
/* The resources are little-endian. */
#define LE16(v) ((short)((((v) & 0xff) << 8) | (((v) >> 8) & 0xff)))
#define LE32(v) ((((v) & 0xff) << 24) | (((v) & 0xff00) << 8) | (((v) >> 8) & 0xff00) | (((v) >> 24) & 0xff))
#else
undefined4 config_error_exit_code();
void sttng_fatal_error(undefined4 code, char *message, undefined4 unused);
#define loader_fatal(message, line) \
    trace("%s\n", (message)); \
    trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\newobj\\loader.cpp", (line)); \
    sttng_fatal_error(0, (message), config_error_exit_code())
#define loader_alloc(bytes, tag, dos_line, mac_line) mem_alloc((bytes), (tag), "..\\newobj\\loader.cpp", (dos_line))
#define LE16(v) (v)
#define LE32(v) (v)
#endif

/** Reads the next little-endian short of a byte cursor and advances it (`*((short *)p)++`). */
#define NEXT_SHORT(p) LE16(*(*(short **)&(p))++)

/** Record tags of object and phaser files. */
enum {
    OBJECT_HEADER = 0x1100, OBJECT_DESCRIPTION = 0x1101, OBJECT_USE = 0x1102, OBJECT_GET = 0x1103,
    OBJECT_LOOK = 0x1104, OBJECT_TIMER = 0x1105,
    RECORD_CONDITION = 0x1106, RECORD_ALTER = 0x1107, RECORD_REACTION = 0x1108, RECORD_COMMAND = 0x1109,
    RECORD_SCREEN = 0x1110, RECORD_PATH = 0x1111, RECORD_GENERAL = 0x1113, RECORD_CONVERSATION = 0x1114,
    RECORD_BEAMDOWN = 0x1115, RECORD_TRIGGER = 0x1116, RECORD_COMMUNICATE = 0x1117, RECORD_CHOICE = 0x1118,
    RECORD_UNUSED_1119 = 0x1119, RECORD_SKIPPED = 0x1120, RECORD_UNUSED_1121 = 0x1121, RECORD_PLANET = 0x1122,
    ENTRY_END = 0x1123, ENTRY_HEADER = 0x1124, BLOCK_END = 0x1125, CHOICE_FIRST = 0x1126, CHOICE_SECOND = 0x1127,
    PHASER_STUN = 0x1136, PHASER_GTP = 0x1137, PHASER_KILL = 0x1138, PHASER_HEADER = 0x1139,
    DESCRIPTION_CONTEXT = 0x1140
};

/** An object reference: id, screen and world (ScummVM `objectID`). */
struct ObjectID {
    byte id, screen, world, unused;
};

/* ---- packed file records ---------------------------------------------------------------------------- */
#pragma pack(1)

/** The 0xf bytes every condition and result record starts with. */
struct RecordHeader {
    short reserved_00;            /**< +0x00 */
    ObjectID object;             /**< +0x02 the owning object; `unused` holds counter1 */
    byte counter2, counter3;     /**< +0x06 */
    byte counter4;               /**< +0x08 the order the results of an entry run in */
    byte type;                   /**< +0x09 */
    byte stop_here;              /**< +0x0a */
    word response_counter;       /**< +0x0b */
    word state_counter;          /**< +0x0d */
};

struct ConditionCheckRecord {
    ObjectID object;
    short x, y, z;
    short universe_x, universe_y, universe_z;
    byte screen, status;
    byte state;                  /**< 0xff = any */
};

struct ConditionRecord {
    RecordHeader header;
    ObjectID target, who_can;    /**< +0x0f */
    ConditionCheckRecord checks[4]; /**< +0x17 */
    short other_x, other_y, other_z; /**< +0x63 */
    short how_close_x, how_close_y, how_close_z; /**< +0x69 */
    word how_close_dist;         /**< +0x6f */
    word skill_check;            /**< +0x71 0 means none */
    word counter;
    byte counter_mode;
};

struct AlterRecord {
    RecordHeader header;
    ObjectID target;             /**< +0x0f */
    word flags;                  /**< +0x13 alter_flags, alter_reset */
    word timer;                  /**< +0x15 */
    word entry_change;
    word anim;                   /**< +0x19 */
    byte state, play_description; /**< +0x1b */
    short x, y, z;      /**< +0x1d */
    short universe_x, universe_y, universe_z;
    char name[20];               /**< +0x29 */
    char hail[100];              /**< +0x3d */
    byte entry_ref[4];
    dword voice_id, voice_group; /**< +0xa5 */
    word voice_subgroup;         /**< +0xad */
    byte exit_cursor, exit_flags;
};

struct ReactionRecord {
    RecordHeader header;
    ObjectID dest;               /**< +0x0f world, screen, entrance */
    word target_type, action_type, damage_amount; /**< +0x13 */
    byte beam_type[4];           /**< +0x19 */
    short dest_x, dest_y, dest_z;       /**< +0x1d */
};

struct CommandRecord {
    RecordHeader header;
    ObjectID target[3];          /**< +0x0f */
    word target_x, target_y;     /**< +0x1b */
    byte command_id;             /**< +0x1f */
};

struct ScreenRecord {
    RecordHeader header;
    byte new_screen, new_entrance, advice_screen; /**< +0x0f */
    word new_advice_id;          /**< +0x12 */
    word new_world;              /**< +0x14 */
    word startup_screen;            /**< +0x16 */
    dword startup_target;
    byte startup_action;
    dword startup_actor, startup_other;
    short startup_argument_14, startup_argument_18;
    word changed_screen;
    byte changed_argument_21, changed_argument_20, changed_argument_22;
    word new_advice_timer;       /**< +0x2e */
};

struct PathStepRecord {
    dword x, y;
    word direction, unused_0a, region, scale;
};

struct PathRecord {
    RecordHeader header;
    byte enable[4];
    byte disable[4];
    PathStepRecord steps[16];    /**< +0x17 */
};

struct GeneralRecord {
    RecordHeader header;
    word movie_id;               /**< +0x0f */
    word sound_id;
    byte option_flag, unused_14;
    word misc;
};

struct ConversationRecord {
    RecordHeader header;
    word world_id, conversation_id, response_id, state_id; /**< +0x0f */
    byte action_id;              /**< +0x17 */
};

struct BeamdownRecord {
    RecordHeader header;
    word world_id;               /**< +0x0f */
    byte reserved_11[0x10];
    word screen_id;              /**< +0x21 */
};

struct TriggerRecord {
    RecordHeader header;
    dword trigger_id;            /**< +0x0f */
    byte enable_trigger;         /**< +0x13 */
};

struct CommunicateRecord {
    RecordHeader header;
    ObjectID target;             /**< +0x0f */
    word conversation_id, situation_id; /**< +0x13 */
    byte hail_type;              /**< +0x17 */
};

struct ChoiceRecord {
    RecordHeader header;
    word x, y;
    char question[100];          /**< +0x13 */
    char choice[2][16];          /**< +0x77 */
    ObjectID object;             /**< +0x97 */
};

struct PlanetRecord {
    RecordHeader header;
    short unused_0f, unused_11, unused_13; /**< +0x0f */
    byte unused_15;
};

/** The fixed part of an object file (record 0x1100). */
struct ObjectRecord {
    int id;                      /**< +0x00 */
    byte screen, reserved_05;     /**< +0x04 */
    short width, height;         /**< +0x06 1 = none */
    short x, y, z;               /**< +0x0a */
    short universe_x, universe_y, universe_z; /**< +0x10 */
    short layer;
    short anim, sprite_id;       /**< +0x18 */
    dword region;                /**< +0x1c */
    signed char flags;           /**< +0x20 */
    char state;                  /**< +0x21 */
    byte entry_counts[3];
    char unused_25;
    byte walk_type;              /**< +0x26 */
    byte description_count;
    char name[24];               /**< +0x28 */
    dword transition;            /**< +0x40 */
    byte reserved_44[0x10];
    short skills, timer;         /**< +0x54 */
    char talk[100];              /**< +0x58 */
    short unused_bc, unused_be;
    byte reserved_c0[4];
    dword voice_id, voice_group;
    short voice_subgroup;
    byte exit_cursor, exit_flags, unused_d0, unused_d1;
};

/** The 10-byte context that may follow a description (record 0x1140). */
struct DescriptionContextRecord {
    int context;
    dword condition;
    word detail;
};

#pragma pack()

/* ---- loaded records ---------------------------------------------------------------------------------- */

/** The 0x14 bytes every loaded result starts with. */
struct Result {
    ObjectID object;             /**< +0x00 */
    dword reserved_04;
    byte counter2, counter3;     /**< +0x08 */
    signed char counter4;        /**< +0x0a the order the results of an entry run in */
    byte type;                   /**< +0x0b RESULT_* */
    byte stop_here;              /**< +0x0c */
    byte _pad0d;
    word response_counter;       /**< +0x0e */
    word state_counter;          /**< +0x10 */
    byte _pad12[2];
};

/** Result::type. */
enum {
    RESULT_ALTER = 0, RESULT_REACTION = 1, RESULT_COMMAND = 2, RESULT_SCREEN = 3, RESULT_PATH = 4,
    RESULT_GENERAL = 5, RESULT_CONVERSATION = 6, RESULT_BEAMDOWN = 7, RESULT_TRIGGER = 8,
    RESULT_COMMUNICATE = 9, RESULT_PLANET = 10, RESULT_CHOICE = 11
};

struct ConditionCheck {
    ObjectID object;
    int x, y, z;
    int universe_x, universe_y, universe_z;
    byte screen, status, _pad[2];
    int state;                   /**< -1 = any */
};

/** A loaded condition (allocator tag `cond`). */
struct Cond : Result {
    byte _pad14[4];
    ObjectID target, who_can;    /**< +0x18 */
    ConditionCheck checks[4];    /**< +0x20 */
    int other_x, other_y, other_z; /**< +0xb0 */
    int how_close_x, how_close_y, how_close_z; /**< +0xbc */
    word how_close_dist;         /**< +0xc8 */
    word skill_check;            /**< +0xca 0xffff = none */
    word counter;             /**< +0xcc */
    byte counter_mode, counter_used;
};

struct AlterR : Result {
    ObjectID target;             /**< +0x14 */
    word flags, timer, anim;     /**< +0x18 */
    byte state, play_description; /**< +0x1e */
    int x, y, z;        /**< +0x20 */
    int universe_x, universe_y, universe_z;
    char name[20];               /**< +0x38 */
    char hail[100];              /**< +0x4c */
    byte entry_ref[4];
    word entry_change, _padb6;
    dword voice_id, voice_group; /**< +0xb8 */
    word voice_subgroup;         /**< +0xc0 */
    byte exit_cursor, exit_flags;
};

struct ReactR : Result {
    ObjectID dest;               /**< +0x14 */
    word target_type, action_type, damage_amount, _pad1e; /**< +0x18 */
    int dest_x, dest_y, dest_z; /**< +0x20 */
    byte beam_type[4];           /**< +0x2c */
};

struct CommandR : Result {
    ObjectID target[3];          /**< +0x14 */
    word target_x, target_y;     /**< +0x20 */
    byte command;                /**< +0x24 */
    byte _pad25[3];
};

struct ScreenR : Result {
    word new_world;              /**< +0x14 */
    byte new_screen, new_entrance, advice_screen, _pad19; /**< +0x16 */
    word new_advice_id;          /**< +0x1a */
    word startup_screen, _pad1e;    /**< +0x1c */
    dword startup_target;
    byte startup_action, _pad25[3];
    dword startup_actor, startup_other;
    int startup_argument_14, startup_argument_18;
    word startup_argument_1c, startup_argument_1e; /**< +0x38 0xffff */
    byte startup_argument_20, startup_argument_21, startup_argument_22, _pad3f; /**< +0x3c 0xff */
    byte changed_argument_20, _pad41;
    word changed_screen;
    byte changed_argument_21, changed_argument_22;
    word new_advice_timer;       /**< +0x46 */
};

struct PathStep {
    dword x, y;
    word direction, unused_0a, region, scale;
};

/** A loaded PATH result. Its first four bytes start at +0x13, inside the common header's padding. */
struct PathR : Result {
    byte enable_rest[3];          /**< +0x14 the last three of the four bytes from +0x13 */
    byte disable[4];          /**< +0x17 */
    byte _pad1b;
    PathStep steps[16];          /**< +0x1c */
};

struct GeneralR : Result {
    word movie_id, sound_id;   /**< +0x14 */
    byte option_flag, unused_19;
    word misc;
};

struct ConvR : Result {
    word world_id, conversation_id, response_id, state_id; /**< +0x14 */
    byte action_id, _pad1d[3];   /**< +0x1c */
};

struct BeamR : Result {
    word world_id;               /**< +0x14 */
    byte reserved_16[0x10];
    word screen_id;              /**< +0x26 */
    byte reserved_28[0x30];
};

struct TriggerR : Result {
    dword trigger_id;            /**< +0x14 */
    byte enable_trigger, _pad19[3]; /**< +0x18 */
};

struct CommR : Result {
    ObjectID target;             /**< +0x14 */
    word conversation_id, situation_id; /**< +0x18 */
    byte hail_type, _pad1d[3];   /**< +0x1c */
};

struct ChoiceR : Result {
    word x, y;
    char question[100];          /**< +0x18 */
    char choice[2][16];          /**< +0x7c */
    ObjectID target;             /**< +0x9c */
    void *branches[2];           /**< +0xa0 the result lists of the two answers */
    byte reserved_a8[4];
};

struct PlanetR : Result {
    int unused_14, unused_18, unused_1c; /**< +0x14 */
    byte unused_20, _pad21[3];
};

/** An object description (allocator tag `desc`). */
struct Desc {
    char text[0xa5];
    byte _pada5[3];
    int context;                 /**< +0xa8 */
    dword condition;             /**< +0xac */
    word detail;                 /**< +0xb0 */
    byte _padb2[2];
};

/** One entry of an object's USE/GET/LOOK/TIMER lists: a condition and the results it runs. */
class MajorOrd {
public:
    Cond *condition;             /**< +0x00 */
    void *results;               /**< +0x04 list of Result*, sorted by Result::counter4 */
    byte reserved_08[0x10];
    void loader_read_entry(char **cursor);
};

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
typedef char check_sizeof_ChoiceR[sizeof(ChoiceR) == 0xac ? 1 : -1];
typedef char check_sizeof_PlanetR[sizeof(PlanetR) == 0x24 ? 1 : -1];
typedef char check_sizeof_Desc[sizeof(Desc) == 0xb4 ? 1 : -1];
typedef char check_sizeof_MajorOrd[sizeof(MajorOrd) == 0x18 ? 1 : -1];
typedef char check_sizeof_ConditionRecord[sizeof(ConditionRecord) == 0x76 ? 1 : -1];
typedef char check_sizeof_AlterRecord[sizeof(AlterRecord) == 0xb1 ? 1 : -1];
typedef char check_sizeof_ObjectRecord[sizeof(ObjectRecord) == 0xd2 ? 1 : -1];

Cond *loader_read_condition(ConditionRecord *record);
AlterR *loader_read_alter(AlterRecord *record);
ReactR *loader_read_reaction(ReactionRecord *record);
CommandR *loader_command_record(CommandRecord *record);
ScreenR *loader_read_screen(ScreenRecord *record);
PathR *loader_read_path(PathRecord *record);
GeneralR *loader_read_general(GeneralRecord *record);
ConvR *loader_read_conversation(ConversationRecord *record);
BeamR *loader_read_beamdown(BeamdownRecord *record);
TriggerR *loader_read_trigger(TriggerRecord *record);
CommR *loader_read_communicate(CommunicateRecord *record);
ChoiceR *loader_read_choice(ChoiceRecord *record);
PlanetR *loader_read_planet(PlanetRecord *record);
Result *loader_skip_result_a(void *record);
Result *loader_skip_result_b(void *record);
Object *loader_read_object_header(ObjectRecord *record);
Desc *loader_read_descriptions(char *record);
MajorOrd *loader_alloc_entry(char **cursor);
void *loader_read_entry_list(char **cursor);

/** @brief Orders two results of an entry by Result::counter4 (the list sort comparator).
 *  @note [asm] DOS 0x9e294, Mac 0x163990 (the comparator in the Mac loader's transition vector at 0x10003e08). */
int loader_compare_results(Result **first, Result **second)
{
    Result *a = *first;
    Result *b = *second;
    return a->counter4 - b->counter4;
}

/** @brief Reads a condition or a group of results and advances the cursor past it.
 *  @note [asm] DOS 0x9e2d1, Mac 0x1639c0 (its jump table at 0x10018768 has the same cases). Results that
 *  repeat (ALTER, REACTION, COMMAND, CONVERSATION, TRIGGER) run until a BLOCK_END tag. A CHOICE is followed by
 *  the result lists of its two answers, each read by a nested call. The results are then sorted by counter4. */
void MajorOrd::loader_read_entry(char **cursor)
{
    MajorOrd branch;
    ChoiceR *choice;
    char *p;
    int size;

    p = *cursor;
    switch ((word)NEXT_SHORT(p)) {
    case RECORD_CONDITION:
        size = NEXT_SHORT(p);
        condition = loader_read_condition((ConditionRecord *)p);
        p += size;
        break;
    case RECORD_ALTER:
        do {
            size = NEXT_SHORT(p);
            results = lists_append(results, loader_read_alter((AlterRecord *)p));
            p += size;
        } while (NEXT_SHORT(p) != BLOCK_END);
        break;
    case RECORD_REACTION:
        do {
            size = NEXT_SHORT(p);
            results = lists_append(results, loader_read_reaction((ReactionRecord *)p));
            p += size;
        } while (NEXT_SHORT(p) != BLOCK_END);
        break;
    case RECORD_COMMAND:
        do {
            size = NEXT_SHORT(p);
            results = lists_append(results, loader_command_record((CommandRecord *)p));
            p += size;
        } while (NEXT_SHORT(p) != BLOCK_END);
        break;
    case RECORD_SCREEN:
        size = NEXT_SHORT(p);
        results = lists_append(results, loader_read_screen((ScreenRecord *)p));
        p += size;
        break;
    case RECORD_PATH:
        size = NEXT_SHORT(p);
        results = lists_append(results, loader_read_path((PathRecord *)p));
        p += size;
        break;
    case RECORD_GENERAL:
        size = NEXT_SHORT(p);
        results = lists_append(results, loader_read_general((GeneralRecord *)p));
        p += size;
        break;
    case RECORD_CONVERSATION:
        do {
            size = NEXT_SHORT(p);
            results = lists_append(results, loader_read_conversation((ConversationRecord *)p));
            p += size;
        } while (NEXT_SHORT(p) != BLOCK_END);
        break;
    case RECORD_BEAMDOWN:
        size = NEXT_SHORT(p);
        results = lists_append(results, loader_read_beamdown((BeamdownRecord *)p));
        p += size;
        break;
    case RECORD_TRIGGER:
        do {
            size = NEXT_SHORT(p);
            results = lists_append(results, loader_read_trigger((TriggerRecord *)p));
            p += size;
        } while (NEXT_SHORT(p) != BLOCK_END);
        break;
    case RECORD_COMMUNICATE:
        size = NEXT_SHORT(p);
        results = lists_append(results, loader_read_communicate((CommunicateRecord *)p));
        p += size;
        break;
    case RECORD_CHOICE:
        size = NEXT_SHORT(p);
        choice = loader_read_choice((ChoiceRecord *)p);
        results = lists_append(results, choice);
        p += size;
        while (LE16(*(short *)p) != BLOCK_END) {
            branch.condition = 0;
            branch.results = 0;
            switch ((word)NEXT_SHORT(p)) {
            case CHOICE_FIRST:
                branch.loader_read_entry(&p);
                choice->branches[0] = branch.results;
                break;
            case CHOICE_SECOND:
                branch.loader_read_entry(&p);
                choice->branches[1] = branch.results;
                break;
            default:
                loader_fatal("Unknown choice type", 0x12d);
                break;
            }
        }
        if (branch.condition != 0) {
            loader_fatal("Wasn't expecting a condition.\n", 0x132);
        }
        NEXT_SHORT(p);
        break;
    case RECORD_UNUSED_1119:
        size = NEXT_SHORT(p);
        results = lists_append(results, loader_skip_result_a(p));
        p += size;
        break;
    case RECORD_SKIPPED:
        size = NEXT_SHORT(p);
        p += size;
        break;
    case RECORD_UNUSED_1121:
        size = NEXT_SHORT(p);
        results = lists_append(results, loader_skip_result_b(p));
        p += size;
        break;
    case RECORD_PLANET:
        size = NEXT_SHORT(p);
        results = lists_append(results, loader_read_planet((PlanetRecord *)p));
        p += size;
        break;
    default:
        loader_fatal("Bad record", 0x161);
        break;
    }
    if (results != 0) {
        lists_sort((ListNode **)&results, (ListCompare)loader_compare_results);
    }
    *cursor = p;
}

/** @brief Reads a counted list of entries (ENTRY_HEADER, then condition/result groups up to ENTRY_END).
 *  @note [asm] DOS 0x9e983, Mac 0x164288. The entry header's payload is skipped. */
void *loader_read_entry_list(char **cursor)
{
    void *list = 0;
    char *p = *cursor;
    MajorOrd *entry = 0;
    int count = (signed char)*p++;

    *cursor = p;
    while (count--) {
        int size;
        if (NEXT_SHORT(*cursor) != ENTRY_HEADER) {
            loader_fatal("bad result record", 0x17d);
        }
        size = NEXT_SHORT(*cursor);
        entry = loader_alloc_entry(cursor);
        list = lists_append(list, entry);
        *cursor = *cursor + size;
        while (LE16(**(short **)cursor) != ENTRY_END) {
            entry->loader_read_entry(cursor);
        }
        *cursor += 2;
    }
    return list;
}

/** @brief Allocates an entry with no condition and no results.
 *  @note [asm] DOS 0x9ea9c, Mac 0x1643fc. The cursor argument is not used. */
MajorOrd *loader_alloc_entry(char **cursor)
{
    MajorOrd *entry = 0;

    entry = (MajorOrd *)loader_alloc(sizeof(MajorOrd), "MajorOrd", 0x196, 0x234);
    if (entry == 0) {
        loader_fatal("malloc failed", 0x197);
    }
    entry->condition = 0;
    entry->results = 0;
    return entry;
}

/** @brief Loads an object file: the header, its descriptions and the USE/GET/LOOK/TIMER entry lists.
 *  @note [asm] DOS 0x9eb39, Mac 0x164494. Entry lists of the same kind are concatenated in file order. */
Object *loader_load_object_file(const char *filename)
{
    unsigned long length;
    char *data;
    char *end;
    char *p;
    void *unused = 0;
    Object *object = 0;

    data = (char *)resmgr_load((undefined4)filename, (SCRIPT *)&length);
    if (data != 0) {
        int more;
        int size;

        end = data + length;
        p = data;
        if (NEXT_SHORT(p) == OBJECT_HEADER) {
            size = NEXT_SHORT(p);
            object = loader_read_object_header((ObjectRecord *)p);
            if (object == 0) {
                loader_fatal("Couldn't load object", 0x1b7);
            }
            p += size;
            more = 1;
            while (more && p < end) {
                switch ((word)NEXT_SHORT(p)) {
                case OBJECT_DESCRIPTION: {
                    char *text;
                    Desc *description;
                    DescriptionContextRecord *context;

                    for (;;) {
                        size = NEXT_SHORT(p);
                        text = p;
                        description = loader_read_descriptions(p);
                        object->descriptions = lists_append(object->descriptions, description);
                        p += size;
                        if (LE16(*(short *)p) == DESCRIPTION_CONTEXT) {
                            p += 2;
                            size = LE16(*(short *)p);
                            NEXT_SHORT(p);
                            context = (DescriptionContextRecord *)p;
                            description->context = LE32(context->context);
                            description->condition = LE32(context->condition);
                            description->detail = LE16(context->detail);
                            p += size;
                        }
                        if (LE16(*(short *)p) == BLOCK_END) {
                            NEXT_SHORT(p);
                            break;
                        }
                        if (NEXT_SHORT(p) != OBJECT_DESCRIPTION) {
                            trace("Confused record description in object %x\n", object->id);
                            loader_fatal("Aborting...", 0x1e7);
                        }
                    }
                    break;
                }
                case OBJECT_USE:
                    object->entries[ENT_USE] = lists_concat(object->entries[ENT_USE], loader_read_entry_list(&p));
                    break;
                case OBJECT_GET:
                    object->entries[ENT_GET] = lists_concat(object->entries[ENT_GET], loader_read_entry_list(&p));
                    break;
                case OBJECT_LOOK:
                    object->entries[ENT_LOOK] = lists_concat(object->entries[ENT_LOOK], loader_read_entry_list(&p));
                    break;
                case OBJECT_TIMER:
                    object->entries[ENT_TIMER] = lists_concat(object->entries[ENT_TIMER], loader_read_entry_list(&p));
                    break;
                default:
                    trace("Record type: %x\n", LE16(((short *)p)[-1]));
                    loader_fatal("Unknown record", 0x1fe);
                    break;
                }
            }
        } else {
            loader_fatal("Bad header", 0x203);
        }
        resmgr_free(data);
        return object;
    }
    loader_fatal("Bad file load", 0x20a);
    return 0;
}

/** @brief Allocates a description and copies its text; the context fields start as "none".
 *  @note [asm] DOS 0x9ef55, Mac 0x164998. Both copy 0xf bytes and then 0x96 bytes. */
Desc *loader_read_descriptions(char *record)
{
    Desc *description = (Desc *)loader_alloc(sizeof(Desc), "desc", 0x214, 0x2e5);
    if (description == 0) {
        loader_fatal("malloc failed", 0x215);
    }
    memcpy(description, record, 0xf);
    memcpy(description->text + 0xf, record + 0xf, 0x96);
    description->context = -1;
    description->condition = 0xffffffff;
    description->detail = 0xffff;
    return description;
}

/** @brief Reads a CONDITION record and its four object checks.
 *  @note [asm] DOS 0x9f02e, Mac 0x164a68. A check state of 0xff becomes -1 (the Mac build sign-extends the
 *  byte; every state in the shipped files is 0xff or below 0x80). A skill check of 0 becomes 0xffff. */
Cond *loader_read_condition(ConditionRecord *record)
{
    Cond *condition;
    int i;

    condition = (Cond *)loader_alloc(sizeof(Cond), "cond", 0x227, 0x2f9);
    if (condition == 0) {
        loader_fatal("malloc failed.", 0x228);
    }
    condition->counter2 = record->header.counter2;
    condition->counter3 = record->header.counter3;
    condition->counter4 = record->header.counter4;
    condition->stop_here = record->header.stop_here;
    condition->response_counter = LE16(record->header.response_counter);
    condition->state_counter = LE16(record->header.state_counter);
    condition->target = record->target;
    condition->who_can = record->who_can;
    for (i = 0; i < 4; ++i) {
        condition->checks[i].object = record->checks[i].object;
        condition->checks[i].x = LE16(record->checks[i].x);
        condition->checks[i].y = LE16(record->checks[i].y);
        condition->checks[i].z = LE16(record->checks[i].z);
        condition->checks[i].universe_x = LE16(record->checks[i].universe_x);
        condition->checks[i].universe_y = LE16(record->checks[i].universe_y);
        condition->checks[i].universe_z = LE16(record->checks[i].universe_z);
        condition->checks[i].screen = record->checks[i].screen;
        condition->checks[i].status = record->checks[i].status;
        condition->checks[i].state = record->checks[i].state == 0xff ? -1 : record->checks[i].state;
    }
    condition->other_x = LE16(record->other_x);
    condition->other_y = LE16(record->other_y);
    condition->other_z = LE16(record->other_z);
    condition->how_close_x = LE16(record->how_close_x);
    condition->how_close_y = LE16(record->how_close_y);
    condition->how_close_z = LE16(record->how_close_z);
    condition->how_close_dist = LE16(record->how_close_dist);
    if ((short)LE16(record->skill_check) == -1 || (short)LE16(record->skill_check) != 0) {
        condition->skill_check = LE16(record->skill_check);
    } else {
        condition->skill_check = 0xffff;
    }
    condition->counter = LE16(record->counter);
    condition->counter_mode = record->counter_mode;
    condition->counter_used = 0;
    return condition;
}

/** @brief Reads an ALTER result: changes to an object's position, state, name and hail.
 *  @note [asm] DOS 0x9f315, Mac 0x164dd8. */
AlterR *loader_read_alter(AlterRecord *record)
{
    AlterR *result = (AlterR *)loader_alloc(sizeof(AlterR), "alterR", 0x25e, 0x347);
    if (result == 0) {
        loader_fatal("malloc failed.", 0x25f);
    }
    result->type = RESULT_ALTER;
    result->object = record->header.object;
    result->counter2 = record->header.counter2;
    result->counter3 = record->header.counter3;
    result->counter4 = record->header.counter4;
    result->stop_here = record->header.stop_here;
    result->response_counter = LE16(record->header.response_counter);
    result->state_counter = LE16(record->header.state_counter);
    result->target = record->target;
    result->flags = LE16(record->flags);
    result->timer = LE16(record->timer);
    result->entry_change = LE16(record->entry_change);
    result->anim = LE16(record->anim);
    result->state = record->state;
    result->play_description = record->play_description;
    result->x = LE16(record->x);
    result->y = LE16(record->y);
    result->z = LE16(record->z);
    result->universe_x = LE16(record->universe_x);
    result->universe_y = LE16(record->universe_y);
    result->universe_z = LE16(record->universe_z);
    strcpy(result->name, record->name);
    strcpy(result->hail, record->hail);
    result->entry_ref[0] = record->entry_ref[0];
    result->entry_ref[1] = record->entry_ref[1];
    result->entry_ref[2] = record->entry_ref[2];
    result->entry_ref[3] = record->entry_ref[3];
    result->voice_id = LE32(record->voice_id);
    result->voice_group = LE32(record->voice_group);
    result->voice_subgroup = LE16(record->voice_subgroup);
    result->exit_cursor = record->exit_cursor;
    result->exit_flags = record->exit_flags;
    return result;
}

/** @brief Reads a REACTION result.
 *  @note [asm] DOS 0x9f582, Mac 0x1650cc. */
ReactR *loader_read_reaction(ReactionRecord *record)
{
    ReactR *result = (ReactR *)loader_alloc(sizeof(ReactR), "reactR", 0x294, 0x381);
    if (result == 0) {
        loader_fatal("malloc failed.", 0x295);
    }
    result->type = RESULT_REACTION;
    result->object = record->header.object;
    result->counter2 = record->header.counter2;
    result->counter3 = record->header.counter3;
    result->counter4 = record->header.counter4;
    result->stop_here = record->header.stop_here;
    result->dest = record->dest;
    result->target_type = LE16(record->target_type);
    result->action_type = LE16(record->action_type);
    result->damage_amount = LE16(record->damage_amount);
    result->beam_type[0] = record->beam_type[0];
    result->beam_type[1] = record->beam_type[1];
    result->beam_type[2] = record->beam_type[2];
    result->beam_type[3] = record->beam_type[3];
    result->dest_x = LE16(record->dest_x);
    result->dest_y = LE16(record->dest_y);
    result->dest_z = LE16(record->dest_z);
    return result;
}

/** @brief Reads a COMMAND result and translates the file's command number.
 *  @note [asm] DOS 0x9f6da, Mac 0x16528c. File commands 2..6 become 2, 1, 4, 5, 0. */
CommandR *loader_command_record(CommandRecord *record)
{
    CommandR *result = (CommandR *)loader_alloc(sizeof(CommandR), "commandR", 0x2b3, 0x3a2);
    if (result == 0) {
        loader_fatal("malloc failed.", 0x2b4);
    }
    result->type = RESULT_COMMAND;
    result->object = record->header.object;
    result->counter2 = record->header.counter2;
    result->counter3 = record->header.counter3;
    result->counter4 = record->header.counter4;
    result->stop_here = record->header.stop_here;
    result->target[0] = record->target[0];
    result->target[1] = record->target[1];
    result->target[2] = record->target[2];
    result->target_x = LE16(record->target_x);
    result->target_y = LE16(record->target_y);
    switch (record->command_id) {
    case 2:
        result->command = 2;
        break;
    case 3:
        result->command = 1;
        break;
    case 4:
        result->command = 4;
        break;
    case 5:
        result->command = 5;
        break;
    case 6:
        result->command = 0;
        break;
    default:
        loader_fatal("Unsupported command type", 0x2dd);
        break;
    }
    return result;
}

/** @brief Reads a SCREEN result.
 *  @note [asm] DOS 0x9f8a1, Mac 0x1654d0. The Mac build sign-extends the low byte of new_world; every
 *  SCREEN record in the shipped files gives the same value either way. */
ScreenR *loader_read_screen(ScreenRecord *record)
{
    ScreenR *result = (ScreenR *)loader_alloc(sizeof(ScreenR), "screenR", 0x2e8, 0x3d7);
    if (result == 0) {
        loader_fatal("malloc failed.", 0x2e9);
    }
    result->type = RESULT_SCREEN;
    result->object = record->header.object;
    result->counter2 = record->header.counter2;
    result->counter3 = record->header.counter3;
    result->counter4 = record->header.counter4;
    result->stop_here = record->header.stop_here;
    result->new_screen = record->new_screen;
    result->new_entrance = record->new_entrance;
    result->advice_screen = record->advice_screen;
    result->new_advice_id = LE16(record->new_advice_id);
    result->new_advice_timer = LE16(record->new_advice_timer);
    result->new_world = LE16(record->new_world);
    result->startup_screen = LE16(record->startup_screen);
    result->startup_target = LE32(record->startup_target);
    result->startup_action = record->startup_action;
    result->startup_actor = LE32(record->startup_actor);
    result->startup_other = LE32(record->startup_other);
    result->startup_argument_14 = LE16(record->startup_argument_14);
    result->startup_argument_18 = LE16(record->startup_argument_18);
    result->startup_argument_1c = 0xffff;
    result->startup_argument_1e = 0xffff;
    result->startup_argument_20 = 0xff;
    result->startup_argument_21 = 0xff;
    result->startup_argument_22 = 0xff;
    result->changed_screen = LE16(record->changed_screen);
    result->changed_argument_21 = record->changed_argument_21;
    result->changed_argument_20 = record->changed_argument_20;
    result->changed_argument_22 = record->changed_argument_22;
    return result;
}

/** @brief Reads a PATH result and its sixteen steps.
 *  @note [asm/data] DOS 0x9fa69, Mac 0x165730. The Mac loop at 0x165830 shifts the index twice (a 0x100-byte
 *  source stride) and copies X into Y, which would read past the 379-byte record; this follows the DOS build. */
PathR *loader_read_path(PathRecord *record)
{
    PathR *result;
    int i;

    result = (PathR *)loader_alloc(sizeof(PathR), "pathR", 0x315, 0x407);
    if (result == 0) {
        loader_fatal("malloc failed.", 0x316);
    }
    result->type = RESULT_PATH;
    result->object = record->header.object;
    result->counter2 = record->header.counter2;
    result->counter3 = record->header.counter3;
    result->counter4 = record->header.counter4;
    result->stop_here = record->header.stop_here;
    for (i = 0; i < 4; ++i) {
        ((byte *)result)[0x13 + i] = record->enable[i];
        result->disable[i] = record->disable[i];
    }
    for (i = 0; i < 16; ++i) {
        result->steps[i].x = LE32(record->steps[i].x);
        result->steps[i].y = LE32(record->steps[i].y);
        result->steps[i].direction = LE16(record->steps[i].direction);
        result->steps[i].unused_0a = LE16(record->steps[i].unused_0a);
        result->steps[i].region = LE16(record->steps[i].region);
        result->steps[i].scale = LE16(record->steps[i].scale);
    }
    return result;
}

/** @brief Reads a GENERAL result (movies and other one-off actions).
 *  @note [asm] DOS 0x9fc1c, Mac 0x16593c. */
GeneralR *loader_read_general(GeneralRecord *record)
{
    GeneralR *result = (GeneralR *)loader_alloc(sizeof(GeneralR), "generalR", 0x338, 0x434);
    if (result == 0) {
        loader_fatal("malloc failed.", 0x339);
    }
    result->type = RESULT_GENERAL;
    result->object = record->header.object;
    result->counter2 = record->header.counter2;
    result->counter3 = record->header.counter3;
    result->counter4 = record->header.counter4;
    result->stop_here = record->header.stop_here;
    result->movie_id = LE16(record->movie_id);
    result->sound_id = LE16(record->sound_id);
    result->option_flag = record->option_flag;
    result->unused_19 = record->unused_14;
    result->misc = LE16(record->misc);
    return result;
}

/** @brief Reads a CONVERSATION result.
 *  @note [asm] DOS 0x9fd23, Mac 0x165a6c. */
ConvR *loader_read_conversation(ConversationRecord *record)
{
    ConvR *result = (ConvR *)loader_alloc(sizeof(ConvR), "convR", 0x350, 0x44c);
    if (result == 0) {
        loader_fatal("malloc failed.", 0x351);
    }
    result->type = RESULT_CONVERSATION;
    result->object = record->header.object;
    result->counter2 = record->header.counter2;
    result->counter3 = record->header.counter3;
    result->counter4 = record->header.counter4;
    result->stop_here = record->header.stop_here;
    result->world_id = LE16(record->world_id);
    result->conversation_id = LE16(record->conversation_id);
    result->response_id = LE16(record->response_id);
    result->state_id = LE16(record->state_id);
    result->action_id = record->action_id;
    return result;
}

/** @brief Reads a BEAMDOWN result.
 *  @note [asm] DOS 0x9fe2c, Mac 0x165ba8. The world is stored before the common header. */
BeamR *loader_read_beamdown(BeamdownRecord *record)
{
    BeamR *result = (BeamR *)loader_alloc(sizeof(BeamR), "beamR", 0x368, 0x464);
    if (result == 0) {
        loader_fatal("malloc failed.", 0x369);
    }
    result->type = RESULT_BEAMDOWN;
    result->world_id = LE16(record->world_id);
    result->object = record->header.object;
    result->counter2 = record->header.counter2;
    result->counter3 = record->header.counter3;
    result->counter4 = record->header.counter4;
    result->stop_here = record->header.stop_here;
    result->screen_id = LE16(record->screen_id);
    return result;
}

/** @brief Reads a TRIGGER result.
 *  @note [asm] DOS 0x9ff0d, Mac 0x165cb4. */
TriggerR *loader_read_trigger(TriggerRecord *record)
{
    TriggerR *result = (TriggerR *)loader_alloc(sizeof(TriggerR), "triggerR", 0x383, 0x47e);
    if (result == 0) {
        loader_fatal("malloc failed.", 0x384);
    }
    result->type = RESULT_TRIGGER;
    result->object = record->header.object;
    result->counter2 = record->header.counter2;
    result->counter3 = record->header.counter3;
    result->counter4 = record->header.counter4;
    result->stop_here = record->header.stop_here;
    result->trigger_id = LE32(record->trigger_id);
    result->enable_trigger = record->enable_trigger;
    return result;
}

/** @brief Reads a COMMUNICATE result.
 *  @note [asm] DOS 0x9ffea, Mac 0x165dcc. */
CommR *loader_read_communicate(CommunicateRecord *record)
{
    CommR *result = (CommR *)loader_alloc(sizeof(CommR), "commR", 0x399, 0x494);
    if (result == 0) {
        loader_fatal("malloc failed.", 0x39a);
    }
    result->type = RESULT_COMMUNICATE;
    result->object = record->header.object;
    result->counter2 = record->header.counter2;
    result->counter3 = record->header.counter3;
    result->counter4 = record->header.counter4;
    result->stop_here = record->header.stop_here;
    result->target = record->target;
    result->conversation_id = LE16(record->conversation_id);
    result->situation_id = LE16(record->situation_id);
    result->hail_type = record->hail_type;
    return result;
}

/** @brief Reads the question and answers of a CHOICE result.
 *  @note [asm] DOS 0xa00e3, Mac 0x165f0c. MajorOrd::loader_read_entry fills the two branch lists. */
ChoiceR *loader_read_choice(ChoiceRecord *record)
{
    ChoiceR *result = (ChoiceR *)loader_alloc(sizeof(ChoiceR), "choiceR", 0x3b0, 0x4ab);
    if (result == 0) {
        loader_fatal("malloc failed.", 0x3b1);
    }
    result->type = RESULT_CHOICE;
    result->object = record->header.object;
    result->counter2 = record->header.counter2;
    result->counter3 = record->header.counter3;
    result->counter4 = record->header.counter4;
    result->stop_here = record->header.stop_here;
    result->x = LE16(record->x);
    result->y = LE16(record->y);
    strcpy(result->question, record->question);
    strcpy(result->choice[0], record->choice[0]);
    strcpy(result->choice[1], record->choice[1]);
    result->target = record->object;
    return result;
}

/** @brief Reads a PLANET result.
 *  @note [asm] DOS 0xa021f, Mac 0x166074. Only stop_here of the common header is kept. */
PlanetR *loader_read_planet(PlanetRecord *record)
{
    PlanetR *result = (PlanetR *)loader_alloc(sizeof(PlanetR), "planetR", 0x3cb, 0x4c7);
    if (result == 0) {
        loader_fatal("malloc failed.", 0x3cc);
    }
    result->type = RESULT_PLANET;
    result->unused_14 = LE16(record->unused_0f);
    result->unused_18 = LE16(record->unused_11);
    result->unused_1c = LE16(record->unused_13);
    result->unused_20 = record->unused_15;
    result->stop_here = record->header.stop_here;
    return result;
}

/** @brief Result tag 0x1119: not loaded.
 *  @note [asm] DOS 0xa02ee, Mac 0x166170. */
Result *loader_skip_result_a(void *record)
{
    return 0;
}

/** @brief Result tag 0x1121: not loaded.
 *  @note [asm] DOS 0xa030b, Mac 0x166178. */
Result *loader_skip_result_b(void *record)
{
    return 0;
}

/** @brief Allocates an object and reads the fixed part of its file.
 *  @note [asm] DOS 0xa0328, Mac 0x166180. A width or height of 1 means none (-1). When the talk text fills
 *  its field and ends in '-', the text is cut before the second '-' from the end. */
Object *loader_read_object_header(ObjectRecord *record)
{
    Object *object;

    object = (Object *)loader_alloc(sizeof(Object), "object", 0x3ec, 0x4eb);
    if (object == 0) {
        loader_fatal("malloc failed.", 0x3ed);
    }
    object->id = LE32(record->id);
    object->screen = record->screen;
    object->width = (short)LE16(record->width) == 1 ? -1 : LE16(record->width);
    object->height = (short)LE16(record->height) == 1 ? -1 : LE16(record->height);
    object->x = LE16(record->x);
    object->y = LE16(record->y);
    object->z = LE16(record->z);
    object->universeX = LE16(record->universe_x);
    object->universeY = LE16(record->universe_y);
    object->universeZ = LE16(record->universe_z);
    object->layer = LE16(record->layer);
    object->anim = LE16(record->anim);
    object->spriteId = LE16(record->sprite_id);
    object->region = LE32(record->region);
    object->flags.packed = record->flags;
    object->state = record->state;
    object->unused_c8 = record->unused_25;
    object->walkType = record->walk_type;
    strcpy(object->name, record->name);
    object->descriptions = 0;
    object->transition = LE32(record->transition);
    object->skills = LE16(record->skills);
    object->timer = LE16(record->timer);
    object->entries[ENT_USE] = 0;
    object->entries[ENT_GET] = 0;
    object->entries[ENT_LOOK] = 0;
    object->entries[ENT_TIMER] = 0;
    strcpy(object->talk, record->talk);
    if (object->talk[0x62] == '-') {
        char *p;

        p = object->talk + 0x61;
        while (*p != '-')
            p--;
        p--;
        while (*p != '-')
            p--;
        p--;
        while (*p == ' ' && object->talk < p)
            p--;
        *p = '\0';
    }
    object->unused_28 = LE16(record->unused_bc);
    object->unused_2c = LE16(record->unused_be);
    object->voiceId = LE32(record->voice_id);
    object->voiceGroup = LE32(record->voice_group);
    object->voiceSubgroup = LE16(record->voice_subgroup);
    object->exitCursor = record->exit_cursor;
    object->exitFlags = record->exit_flags;
    object->unused_c0 = record->unused_d0;
    object->unused_c1 = record->unused_d1;
    object->signature = 0x424f214a;
    object->abilities = 0;
    *(dword *)(object->_padfc + 0) = 0;
    object->timerDeadline = diff_game_clock();
    return object;
}

/** @brief Loads the phaser reactions of an object (p_<id>.bst): the header, then the stun, GTP and kill lists.
 *  @note [asm] DOS 0xa06b9, Mac 0x1665e0. The header's list fields are cleared in the resource before the copy.
 *  Without a resource the object gets an empty record. */
PhaserData *loader_load_phaser_file(int id)
{
    char filename[80];
    int size;
    unsigned long length;
    char *end;
    char *data;
    char *p;
    PhaserData *header = 0;
    PhaserData *phaser = 0;
    char more;

    phaser = (PhaserData *)loader_alloc(sizeof(PhaserData), "PhaserData", 0x443, 0x54c);
    sprintf(filename, "p_%06x.bst", id);
    data = (char *)resmgr_load((undefined4)filename, (SCRIPT *)&length);
    if (data != 0) {
        end = data + length;
        p = data;
        if (NEXT_SHORT(p) != PHASER_HEADER) {
            loader_fatal("Bad phaser record", 0x44c);
        }
        size = NEXT_SHORT(p);
        header = (PhaserData *)p;
        p += size;
        header->entries[0] = 0;
        header->entries[1] = 0;
        header->entries[2] = 0;
        phaser->id = LE32(header->id);
        phaser->unused_04 = LE16(header->unused_04);
        phaser->max_health = header->max_health;
        phaser->health = phaser->max_health;
        phaser->initial_stun_health = header->initial_stun_health;
        phaser->stun_health = header->initial_stun_health;
        phaser->stunned = 0;
        phaser->unused_0b = header->gtp_max_setting;
        phaser->gtp_max_setting = header->damage_min_setting;
        phaser->damage_min_setting = header->stunned;
        phaser->gtp_min_setting = header->unused_0b;
        phaser->deadline_1c = 0;
        phaser->deadline_20 = 0;
        more = 1;
        while (more && p < end) {
            switch ((word)NEXT_SHORT(p)) {
            case PHASER_STUN:
                if (phaser->entries[0] != 0) {
                    loader_fatal("unexpected stun record", 0x46b);
                }
                phaser->entries[0] = loader_read_entry_list(&p);
                break;
            case PHASER_GTP:
                if (phaser->entries[1] != 0) {
                    loader_fatal("unexpected gtp record", 0x472);
                }
                phaser->entries[1] = loader_read_entry_list(&p);
                break;
            case PHASER_KILL:
                if (phaser->entries[2] != 0) {
                    loader_fatal("unexpected kill record", 0x479);
                }
                phaser->entries[2] = loader_read_entry_list(&p);
                break;
            default:
                loader_fatal("Unknown phaser record", 0x47e);
                break;
            }
        }
        resmgr_free(data);
    }
    return phaser;
}

/** @brief Reads phaser.map: the hexadecimal ids of the objects that have a phaser file, one per line.
 *  @note [asm] DOS 0xa0a45, Mac 0x16695c. Lines starting with '#' are comments. The result is a count followed
 *  by the ids. The first pass's shift of the scanned id is dead code in the original. */
void *loader_load_phaser_map(int world)
{
    size_t bytes = 0;
    unsigned long length;
    int count;
    long id;
    dword *map;
    char *data;
    char *p;
    char *end;
    int i;
    long value;

    data = (char *)resmgr_load((undefined4)"phaser.map", (SCRIPT *)&length);
    end = data + length;
    p = data;
    bytes = 8;
    count = 0;
    do {
        if (*p != '#') {
            sscanf(p, "%lx", &id);
            id >>= 16;
            bytes += 4;
            count++;
        }
        p = strchr(p, '\n');
        if (p == 0)
            break;
        p++;
        if (*(signed char *)p == 0x1a)
            break;
    } while (p < end);
    if (bytes == 8) {
        return 0;
    }
    map = (dword *)loader_alloc(bytes, "PhaserTable", 0x4b7, 0x5d3);
    if (map == 0) {
        loader_fatal("No more memory.", 0x4b8);
    }
    map[0] = count;
    p = data;
    i = 0;
    while (i < count) {
        if (*p != '#') {
            char *s;
            for (s = p; (bool)isspace(*s); ++s)
                ;
            sscanf(s, "%x", &id);
            value = id;
            map[i++ + 1] = value;
        }
        p = strchr(p, '\n') + 1;
    }
    resmgr_free(data);
    return map;
}
