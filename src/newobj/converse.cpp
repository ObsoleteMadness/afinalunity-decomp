/** @file converse.cpp
 *  @brief Conversations: loads the situations of a conversation file (wWWcNNN.bst), offers the responses, speaks the replies, applies
 *  change-acts and keeps the replay history.
 *
 *  Original source file `..\newobj\converse.cpp` (its allocation and fatal-error line numbers survive in the DOS build).  DOS STTNG.OVL
 *  0x9ac1c-0x9e294, the functions in the original's link order.  Built without optimisation, so the code follows the original statement
 *  for statement; like the original it declares many locals in the middle of a block (C++ style), which decides their stack slots.
 *
 *  State that lives for the whole game is kept in three growing tables, saved by `saveio_conversations`:
 *  - the conversations seen so far (`Conversation`, 12 bytes each),
 *  - their situations (`ConvSituation`, 12 bytes each), once a conversation has been unloaded,
 *  - the response states (one byte per response: 1 SET, 2 ENABLED, 3 DISABLED, 4 LOCKED).
 *  A loaded situation also has its responses (`Response`), built from the file and freed again by `converse_free_situation`.
 *  See docs/engine/conversations.md. */
#include "fatal.h"
#include "codes.h"
#include "platform.h"
#include "lists.h"
#include "loader.h"
#include "object.h"
#include "results.h"
#include "sprite.h"
#include "newwins.h"
#include "trace.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "object_codes.h"
#include "config.h"
#include "converse.h"
#include "hail.h"
#include "cpputils.h"
#include "diff.h"
#include "resmgr.h"
#include "result.h"
#include "sounds.h"
#include "sttng.h"
#include "talk.h"
#include "util.h"
#include "screen_size.h"
#define LAST_VOICES 3                    /**< voice files kept for Backspace */
#define REPLAY_TEXT_SPARE 6              /**< room for the marks put round a text */
#define VOICE_CODE_STEP 4                /**< speaker, group and two digits of a line at the end of a text */
#define REPLAY_MARK 0xff                 /**< after a 0: a line follows; twice: the record ends */
#define REPLAY_LINE_MARK_BYTES 2
#define SEPARATOR_LENGTH 2               /**< of the ": " after the name */
#define CHANGE_LISTS 4                   /**< a reply disables, sets, enables and locks others */
#define VOICE_CODE_END 0xfd              /**< the column of a choice line where its trailing voice codes end */
#define CUT_MARK 0x7f                    /**< written behind the cut, where the codes were */
#define CREW_IDS 0x10                    /**< object ids below this are the crew's */
#define NOT_CREW 0xff                    /**< replay record: the speaker is not one of the crew */

/* Places on the screen: left, top, right, bottom (or left, top). */
#define DIALOG_CENTRE 0x140, 200                 /**< of the text windows */
#define MOST_RESPONSES 100              /**< places for the answers on offer; not checked */
/* A replay record, one conversation: its length, then its lines, then two bytes 0xff. */
#define REPLAY_LENGTH_BYTES 4           /**< the length at the start: a record that is no longer than this has no lines */
#define REPLAY_LINE_BYTES 6             /**< a line: world, conversation, situation, response, speaker, number of the answer's text */
#define REPLAY_END_BYTES 2
#define MOST_REPLAYS 9                  /**< older conversations are dropped */

/* ---- globals and types ---- */
class SCRIPT;
class NewwinsWindow;
class Sprite;
struct Object;
struct AudioSample;
extern Object *g_action_object;                                      /**< DOS 0x2115c0 the object of the outermost action */
extern NewwinsWindow g_main_window;                                         /**< DOS 0x18aa44 */
extern int g_sound_volume;                                           /**< DOS 0x102ac4 */

#if defined(PLATFORM_MAC)
void mac_fatal_error(int code, char *message);
#define converse_fatal(message, line) mac_fatal_error(1, (message))
#else
#define converse_fatal(message, line) FATAL_ERROR(message, "..\\newobj\\converse.cpp", line)
#endif
#define CONVERSE_FILE "..\\newobj\\converse.cpp"

/** Reads the next short of a byte cursor and advances it (as loader.cpp). */
#define LE16(v) FILE_16(v)
#define LE32(v) FILE_32(v)
#define NEXT_SHORT(p) LE16(*(*(short **)&(p))++)

/** Record tags of a conversation file. */
enum {
    CONV_END = 0x1125, CONV_RESPONSE = 0x1128, CONV_WHOCANSAY = 0x1129,
    CONV_DISABLE = 0x1130, CONV_SET = 0x1131, CONV_ENABLE = 0x1132, CONV_LOCK = 0x1133,
    CONV_TEXT = 0x1134, CONV_RESULT = 0x1135
};

/** Response states (one byte per response). */


/** Speaker values: 0x10 is anyone; 0x20-0x30 is a crew member anywhere, 0x30-0x40 one on the away team. */
enum { SPEAKER_ANY = 0x10, RESPONDER_CREW = 0x20, RESPONDER_AWAY_CREW = 0x30, RESPONDER_END = 0x40 };

/** The voice of a line: `.vac` id, group and subgroup. */
struct ConvVoice {
    int id;                      /**< +0x00 */
    int group;                   /**< +0x04 */
    short subgroup;              /**< +0x08 */
};
#define CONV_VOICE_FIELDS "i2 h"

/** A change-act of a response: sets the state of another response of the same conversation. */
struct ChangeAct {
    short situation;             /**< +0x00 */
    short response;              /**< +0x02 */
    ChangeAct *next;             /**< +0x04 */
};

/** One possible reply (TEXT block). */
struct ConvText {
    char *text;                  /**< +0x00 */
    ConvVoice voice;             /**< +0x04 */
    short _pad0e;
    ConvText *next;              /**< +0x10 */
};

/** A response of a loaded situation. */
struct Response {
    int id;                      /**< +0x00 response number in the situation, index of its state */
    char *text;                  /**< +0x04 the choice-list line; empty or " " for an automatic response */
    ConvVoice voice;             /**< +0x08 voice of the choice line */
    short _pad12;
    dword who;                   /**< +0x14 WHOCANSAY bits of the speakers; -1 anyone */
    int unused_who_value;                /**< +0x18 */
    int next_situation;          /**< +0x1c -1 ends the conversation */
    ChangeAct *disables;         /**< +0x20 CHANGEACT 0x1130: state 3 */
    ChangeAct *sets;             /**< +0x24 CHANGEACT 0x1131: state 1 */
    ChangeAct *enables;          /**< +0x28 CHANGEACT 0x1132: state 2 */
    ChangeAct *locks;            /**< +0x2c CHANGEACT 0x1133: state 4 */
    void *results;               /**< +0x30 RESULT entry list */
    int responder;               /**< +0x34 who answers (object id, 0x10 the selected crew member, 0x20/0x30 + crew id) */
    int unused_responder_value;                /**< +0x38 */
    ConvText *texts;             /**< +0x3c */
    Response *next;              /**< +0x40 */
};

/** A situation: its response states and, while loaded, its responses. */
struct ConvSituation {
    short response_count;        /**< +0x00 */
    short state_offset;          /**< +0x02 index of the states in g_response_states, once unloaded */
    signed char *states;         /**< +0x04 */
    Response *responses;         /**< +0x08 */
};
RECORD_FIELDS(ConvSituation, "h2 p2")

/** A conversation seen in this game. */
struct Conversation {
    signed char world;           /**< +0x00 */
    signed char id;              /**< +0x01 */
    short situation_count;       /**< +0x02 */
    short first_situation;       /**< +0x04 index in g_situations, -1 while the situations are its own allocation */
    short _pad06;
    ConvSituation *situations;   /**< +0x08 */
};
RECORD_FIELDS(Conversation, "b2 h3 p")

/** RESPONSE record (tag 0x1128) after its situation number. */
struct ResponseRecord {
    short id;                    /**< +0x000 */
    char text[0xff];             /**< +0x002 */
    signed char state;           /**< +0x101 initial state */
    byte editor_pointer_a[4];       /**< in the files it looks like an old pointer of the editor [data] */
    short unused_who_value;             /**< +0x106 0 or -1 in the files; copied, never tested */
    short next_situation;        /**< +0x108 */
    byte editor_pointers_b[0x14];    /**< old editor pointers [data] */
    int responder;               /**< +0x11e */
    short unused_responder_value;             /**< +0x122 -1 or 0 in the files; copied, never tested */
    byte editor_pointers_c[8];       /**< old editor pointers [data] */
    ConvVoice voice;             /**< +0x12c */
};

/** TEXT record (tag 0x1134). */
struct TextRecord {
    char text[0x103];            /**< +0x000 */
    ConvVoice voice;             /**< +0x103 */
};


/* ---- the conversation tables (saved) ---- */
extern int g_state_capacity;               /**< DOS 0x211520 */
extern int g_state_count;                  /**< DOS 0x211524 */
extern signed char *g_response_states;     /**< DOS 0x211528 */
extern int g_situation_capacity;           /**< DOS 0x21152c */
extern int g_situation_count;              /**< DOS 0x211530 */
extern ConvSituation *g_situations;        /**< DOS 0x211534 */
extern int g_conversation_capacity;        /**< DOS 0x211538 */
extern int g_conversation_count;           /**< DOS 0x21153c */
extern Conversation *g_conversations;      /**< DOS 0x211540 */

/* ---- the conversation in progress and the replay history ---- */
extern int g_converse_active;              /**< DOS 0x2114d8 set while a conversation runs */
extern Sprite *g_turned_sprite;              /**< DOS 0x2114dc the speaker's sprite while it faces the responder */
extern int g_turned_idle;                  /**< DOS 0x2114e0 animation to restore afterwards, -1 none */
extern int g_talk_animation;               /**< DOS 0x1683ac */
extern int g_idle_animation;               /**< DOS 0x1683b0 */
extern int g_replay_capacity;              /**< DOS 0x2114e4 */
extern int g_replay_used;                  /**< DOS 0x2114e8 bytes of g_replay_record in use */
extern byte *g_replay_record;              /**< DOS 0x2114ec the record being written: length dword, then the lines */
extern ListNode *g_replay_list;                /**< DOS 0x2114f0 the nine newest records, newest first */
#define VOICE_NAME_SIZE 0xe                    /**< "fe04025a.vac" and its end, rounded up */
extern char *g_last_voices[3];             /**< DOS 0x1683b4 the last three voice files, replayed by Backspace */
extern int g_replay_recording;             /**< DOS 0x1683c0 */

/* ---- the globals block (saveio_globals) ---- */
extern Point16 g_choice_position;              /**< DOS 0x102f14 */
extern Point16 g_bubble_position;              /**< DOS 0x102f18 */
extern int g_course_pending;                /**< DOS 0x210350 */
extern signed char g_departure_movie;      /**< DOS 0x159ebc: how many of the warp movies have been shown */
extern int g_away_phaser_row;               /**< DOS 0x20fdc8 */


/** Points a conversation whose situations were moved to the shared tables at them again (they move when the tables grow). */
#define CONV_LINK(conv, situation) \
    if ((conv)->first_situation != -1) { \
        (conv)->situations = g_situations + (conv)->first_situation; \
        (conv)->situations[situation].states = g_response_states + (conv)->situations[situation].state_offset; \
    }

/** Whether a text ends in a voice code: its character `pos`, at p, is the last one and a '@'.  The original looks at the character first,
    even when the text is shorter; elsewhere the memory after a text need not exist. */
#if defined(PLATFORM_DOS)
#define ENDS_IN_VOICE_CODE(text, pos, p) (*p == '@' && strlen(text) - 1 == pos)
#else
#define ENDS_IN_VOICE_CODE(text, pos, p) (strlen(text) - 1 == pos && *p == '@')
#endif

/** Strips the trailing `@…@` voice codes from a choice line and marks the cut with 0x7f. */
#define STRIP_VOICE_CODES(text, pos, p) \
    pos = VOICE_CODE_END; \
    p = (text) + pos; \
    if (ENDS_IN_VOICE_CODE(text, pos, p)) { \
        do p += -1; while (*p != '@'); \
        p--; \
        while (*p == ' ') p--; \
        p[1] = 0; \
        p[2] = CUT_MARK; \
    }

/** @brief Offers the responses of a situation, lets the player choose, speaks the reply and runs its change-acts and results.
 *  @param conv_ref the conversation; it is re-fetched after anything that may grow the conversation table.
 *  @param first nonzero the first time the conversation is entered: SET responses become ENABLED.  Cleared on return.
 *  @return the next situation, or -1 when the conversation ends (also when nothing can be said).
 *  @note [asm] DOS 0x9ac1c, Mac 0x15c4b0. */
int converse_run_situation(Conversation **conv_ref, int situation, int speaker, int *first)
{
    int count;
    Response *response;
    int voice_group;
    int voice_subgroup;
    int voice_id;
    ChangeAct *act;
    byte *line;
    signed char on_team;

    count = 0;
    if (g_vmstate->flag0)
        return -1;
    if ((*conv_ref)->situation_count <= situation) {
        converse_fatal("Situation not found", 0x77);
    }
    {
    dword mask;
    if (speaker >= SPEAKER_ANY || speaker == -1)
        mask = 1 << ANYBODY_ID;
    else
        mask = 1 << speaker;
    CONV_LINK(*conv_ref, situation);
    response = (*conv_ref)->situations[situation].responses;
    Object *speaker_object;
    if (speaker >= 0) {
        speaker_object = object_find(speaker);
        on_team = lists_find_node(g_vmstate->awayTeam, speaker_object) != 0 ? (char)1 : (char)0;
    } else {
        speaker_object = 0;
        on_team = 1;
    }
    int id;
    Object *responder;
    int pos;
    char *p;
    char *texts[MOST_RESPONSES];
    Response *responses[MOST_RESPONSES];
    while (response != 0) {
        if ((response->who == -1 && (*response->text == ' ' || *(signed char *)response->text == 0))
            || ((response->who & mask) != 0
                && (g_vmstate->world == 0 || g_vmstate->world == WORLD_ENTERPRISE || (speaker <= SPEAKER_ANY ? on_team : 1) != 0))) {
            if ((*conv_ref)->situations[situation].states[response->id] == RESPONSE_SET && *first != 0)
                (*conv_ref)->situations[situation].states[response->id] = RESPONSE_ENABLED;
            if (response->responder != -1) {
                id = response->responder != SPEAKER_ANY ? response->responder : g_vmstate->selectedId;
                if (id >= RESPONDER_AWAY_CREW && id <= RESPONDER_END) {
                    id += -RESPONDER_AWAY_CREW;
                    responder = object_find(id);
                    if (lists_find_node(g_vmstate->awayTeam, responder) == 0 && ((*conv_ref)->world > 0 && (*conv_ref)->world < WORLD_COMBAT))
                        responder = 0;
                } else {
                    if (id >= RESPONDER_CREW && id <= RESPONDER_AWAY_CREW)
                        id += -RESPONDER_CREW;
                    responder = object_find(id);
                    if (id < CREW_ID_LIMIT && response->responder < CREW_ID_LIMIT) {
                        if (lists_find_node(g_vmstate->awayTeam, responder) == 0 && ((*conv_ref)->world > 0 && (*conv_ref)->world < WORLD_COMBAT)) {
                            response = response->next;
                            continue;
                        }
                    }
                }
            } else {
                responder = 0;
            }
            if ((*conv_ref)->situations[situation].states[response->id] == RESPONSE_ENABLED
                && (responder == 0 || ((responder->flags.packed & OBJ_ACTIVE) ? 1 : 0) != 0)) {
                STRIP_VOICE_CODES(response->text, pos, p);
                texts[count] = response->text;
                responses[count++] = response;
            }
        }
        response = response->next;
    }
    if (count == 0)
        return -1;
    int animation;
    if (speaker_object != 0) {
     if (g_turned_sprite == 0) {
        if (count > 1 || *texts[0]) {
            if ((*conv_ref)->world > 0 && (*conv_ref)->world < WORLD_COMBAT) {
                if (responder != 0 && responder->screen == g_vmstate->screen) {
                    g_turned_sprite = speaker_object->sprite;
                    if (g_turned_sprite != 0 && (g_turned_sprite->get_flags() & SPRITE_SHOWN)) {
                        if (g_turned_sprite->get_object()->y >= responder->y - 3) {
                            if (g_turned_sprite->get_object()->x < responder->x) {
                                animation = ANIM_TURN_RIGHT;
                                g_turned_idle = ANIM_TURN_BACK_FROM_RIGHT;
                                g_talk_animation = ANIM_TALK_RIGHT;
                                g_idle_animation = ANIM_IDLE_RIGHT;
                            } else {
                                animation = ANIM_TURN_LEFT;
                                g_turned_idle = ANIM_TURN_BACK_FROM_LEFT;
                                g_talk_animation = ANIM_TALK_LEFT;
                                g_idle_animation = ANIM_IDLE_LEFT;
                            }
                            g_turned_sprite->set_animation(animation);
                            while (g_turned_sprite->get_animation() == animation) {
                                newwins_run_window_events(g_turned_sprite, RUN_ONCE_RESTING);
                                screen_update_frame();
                            }
                        } else {
                            g_turned_idle = ANIM_TALK_END;
                            g_talk_animation = ANIM_TALK;
                            g_idle_animation = ANIM_TALK_IDLE;
                        }
                    }
                }
            } else {
                g_turned_idle = 0;
                g_talk_animation = 2;
                g_idle_animation = 1;
            }
        } else if (count == 1 && *texts[0]) {
            response = responses[0];
        }
     }
    }
    int choice;
    if (count > 1) {
        ScrollTextWindow *window = new (CONVERSE_FILE, 0x122) ScrollTextWindow(DIALOG_CENTRE, texts, count);
        choice = (short)newwins_run_window_events(window, RUN_LOOP_RESTING_B);
        delete window;
        response = responses[choice];
    } else {
        choice = 0;
        response = responses[0];
    }
    switch (response->voice.group) {
    case VOICE_TURN_LEFT:
        animation = ANIM_TURN_LEFT;
        g_turned_idle = ANIM_TURN_BACK_FROM_LEFT;
        g_talk_animation = ANIM_TALK_LEFT;
        g_idle_animation = ANIM_IDLE_LEFT;
        if (g_turned_sprite == 0)
            g_turned_sprite = speaker_object->sprite;
        g_turned_sprite->set_animation(animation);
        while (g_turned_sprite->get_animation() == animation) {
            newwins_run_window_events(g_turned_sprite, RUN_ONCE_RESTING);
            screen_update_frame();
        }
        break;
    case VOICE_TURN_RIGHT:
        animation = ANIM_TURN_RIGHT;
        g_turned_idle = ANIM_TURN_BACK_FROM_RIGHT;
        g_talk_animation = ANIM_TALK_RIGHT;
        g_idle_animation = ANIM_IDLE_RIGHT;
        if (g_turned_sprite == 0)
            g_turned_sprite = speaker_object->sprite;
        g_turned_sprite->set_animation(animation);
        if (g_turned_sprite != 0 && (g_turned_sprite->get_flags() & SPRITE_SHOWN)) {
            while (g_turned_sprite->get_animation() == animation) {
                newwins_run_window_events(g_turned_sprite, RUN_ONCE_RESTING);
                screen_update_frame();
            }
        }
        break;
    case VOICE_ESCAPE: {
        voice_group = -1;
        voice_subgroup = -1;
        voice_id = -1;
        int escape = VOICE_CODE_END;
        p = texts[choice] + escape;
        if (*p == '@' && ((signed char *)p)[1] == 0) {
            if ((bool)isdigit(p[-VOICE_CODE_STEP])) { /* as bool: the original tests the table byte directly */
                do {
                    if (((signed char *)p)[-VOICE_CODE_STEP] == speaker + '0')
                        break;
                    p += -VOICE_CODE_STEP;
                } while (p[-1] != '@');
                if (p[-1] != '@') {
                    voice_group = VOICE_CONVERSATION;
                    sscanf(p - (VOICE_CODE_STEP - 1), "%1x%02x", &voice_subgroup, &voice_id);
                }
            }
        } else {
            trace("Invalid escape code for converse string\n");
        }
        break;
    }
    default:
        voice_group = response->voice.group;
        voice_subgroup = response->voice.subgroup;
        voice_id = response->voice.id;
        break;
    }
    if (*texts[choice]) {
        if (speaker_object != 0)
            sound_set_pan(0, PAN_AT(speaker_object->x));
        newwins_run_window_events(&g_main_window, RUN_ONCE_RESTING);
        TalkWindow *bubble = new (CONVERSE_FILE, 0x17e) TalkWindow(DIALOG_CENTRE, texts[choice], speaker,
            talk_format_voice_name(0, speaker, voice_group, voice_subgroup, voice_id), g_talk_animation, g_idle_animation);
        newwins_run_window_events(bubble, RUN_LOOP_RESTING_B);
        delete bubble;
    }
    cpputils_grow_array((void **)&g_replay_record, &g_replay_capacity, g_replay_used + REPLAY_LINE_BYTES, 1, "replay");
    byte *entry;
    if ((g_replay_recording != 0 && *texts[choice]) || (response->texts != 0 && *response->texts->text)) {
        line = g_replay_record + g_replay_used;
        entry = line + 2;
        line[0] = (*conv_ref)->world;
        line[1] = (*conv_ref)->id;
        entry[0] = situation;
        entry[1] = response->id;
        entry[2] = speaker >= CREW_IDS ? NOT_CREW : speaker;
        entry[3] = 0;
        g_replay_used += REPLAY_LINE_BYTES;
    }
    if (response->texts != 0) {
        int text_count = 0;
        ConvText *text;
        text = response->texts;
        while (text != 0) {
            text_count++;
            text = text->next;
        }
        text = response->texts;
        char reply[0x200];
        strcpy(reply, response->texts->text);
        text_count--;
        int length = strlen(response->texts->text);
        if (length < VOICE_CODE_END || response->texts->text[VOICE_CODE_END] != '>') {
            if (text_count) {
                int pick = (rand() >> 3) % (text_count + 1);
                while (pick--)
                    text = text->next;
                strcpy(reply, response->texts->text);
            }
            if (g_replay_recording != 0 && *reply)
                entry[3] = text_count;
        } else {
            strcpy(reply + strlen(reply) - 1, response->texts->next->text);
        }
        if (*reply) {
            int who = response->responder;
            if (who >= RESPONDER_CREW && who <= RESPONDER_AWAY_CREW)
                who += -RESPONDER_CREW;
            if (who >= RESPONDER_AWAY_CREW && who <= RESPONDER_END) {
                who += -RESPONDER_AWAY_CREW;
                responder = object_find(who);
                if (lists_find_node(g_vmstate->awayTeam, responder) == 0 && ((*conv_ref)->world > 0 && (*conv_ref)->world < WORLD_COMBAT))
                    responder = 0;
            } else {
                responder = object_find(who);
            }
            if (who == -1) {
                trace("Responder for ACTIONID %x is EMPTY!!!!!\n", response->id);
            } else if (responder != 0) {
                int talk = -1;
                int idle = -1;
                if (responder->sprite != 0 && responder->spriteKind == GAME_SPRITE) {
                    talk = 2 /* the animation numbers of a face */;
                    idle = 0;
                    int state = responder->sprite->get_state_flags();
                    if (state & SCRIPT_IDLE_IS_3) {
                        idle = 3;
                    } else if (state & SCRIPT_IDLE_IS_1) {
                        idle = 1;
                    } else if (state & SCRIPT_OF_PERSON) {
                        int current = responder->sprite->get_animation();
                        talk = -1;
                        idle = -1;
                        if (current > ANIM_AIMS || (current > WALK_TO_RIGHT && current < WALK_TO_LEFT)) {
                            if (g_turned_sprite == 0 || responder->id != g_turned_sprite->get_object()->id) {
                                talk = ANIM_TALK;
                                idle = ANIM_TALK_IDLE;
                            }
                        }
                    }
                }
                if (responder != 0)
                    sound_set_pan(0, PAN_AT(responder->x));
                newwins_run_window_events(&g_main_window, RUN_ONCE_RESTING);
                TalkWindow *bubble = new (CONVERSE_FILE, 0x1fa) TalkWindow(DIALOG_CENTRE, reply, who,
                    talk_format_voice_name(0, who, text->voice.group, text->voice.subgroup, text->voice.id), talk, idle);
                newwins_run_window_events(bubble, RUN_LOOP_RESTING_B);
                delete bubble;
            }
        }
    }
    int index;
    for (index = 0; index < g_conversation_capacity; ++index) {
        if (g_conversations[index].world == (*conv_ref)->world && g_conversations[index].id == (*conv_ref)->id)
            break;
    }
    act = response->disables;
    while (act != 0) {
        converse_apply_change_act((*conv_ref)->world, (*conv_ref)->id, act->situation, act->response, RESPONSE_DISABLED);
        *conv_ref = &g_conversations[index];
        act = act->next;
        CONV_LINK(*conv_ref, situation);
    }
    act = response->sets;
    while (act != 0) {
        converse_apply_change_act((*conv_ref)->world, (*conv_ref)->id, act->situation, act->response, RESPONSE_SET);
        *conv_ref = &g_conversations[index];
        act = act->next;
        CONV_LINK(*conv_ref, situation);
    }
    act = response->enables;
    while (act != 0) {
        converse_apply_change_act((*conv_ref)->world, (*conv_ref)->id, act->situation, act->response, RESPONSE_ENABLED);
        *conv_ref = &g_conversations[index];
        act = act->next;
        CONV_LINK(*conv_ref, situation);
    }
    act = response->locks;
    while (act != 0) {
        converse_apply_change_act((*conv_ref)->world, (*conv_ref)->id, act->situation, act->response, RESPONSE_LOCKED);
        *conv_ref = &g_conversations[index];
        act = act->next;
        CONV_LINK(*conv_ref, situation);
    }
    CTX ctx;
    ctx.my = g_action_object != 0 ? g_action_object : speaker_object;
    ctx.action = 0;
    ctx.other = -1;
    ctx.who = speaker;
    ctx.x = -1;
    ctx.y = -1;
    if (response->results != 0) {
        result_run_entries(&ctx, (ListNode *)response->results);
        *conv_ref = &g_conversations[index];
        CONV_LINK(*conv_ref, situation);
    }
    newwins_run_window_events(&g_main_window, RUN_ONCE_RESTING);
    screen_update_frame();
    *first = 0;
    return response->next_situation;
    }
}

/** @brief Loads one conversation file into a conversation: its responses, their texts, who can say them, change-acts and results.
 *  @param first nonzero when the conversation is new: the response states take the file's initial states.
 *  @note [asm] DOS 0x9c05f, Mac 0x15d818. */
void converse_load_situation(Conversation *conv, int first)
{
    int more;
    char name[256];
    char *data;
    char *end;
    char *p;
    int unused;
    int size;
    int length;
    ConvSituation *sit;

    unused = 0;
    sprintf(name, "w%03xc%03d.bst", (int)conv->world, (int)conv->id);
    data = (char *)resmgr_load(name, &length);
    if (data != 0) {
        end = data + length;
        p = data;
        more = 1;
        while (more) {
            switch (NEXT_SHORT(p)) {
                int situation;
            case CONV_RESPONSE: {
                situation = NEXT_SHORT(p);
                size = sizeof(ResponseRecord);
                ResponseRecord *record = (ResponseRecord *)p;
                if (conv->situation_count <= situation) {
                    sit = (ConvSituation *)util_alloc_zeroed_array((situation + 1) * sizeof(ConvSituation), CONVERSE_FILE, 0x284);
                    for (int i = 0; i <= situation; ++i) {
                        sit[i].response_count = 0;
                        sit[i].states = 0;
                        sit[i].responses = 0;
                    }
                    if (conv->situations != 0) {
                        memcpy(sit, conv->situations, conv->situation_count * sizeof(ConvSituation));
                        util_free(conv->situations);
                    }
                    conv->situations = sit;
                    conv->situation_count = situation + 1;
                }
                sit = &conv->situations[situation];
                if (LE16(record->id) >= sit->response_count) {
                    signed char *states = (signed char *)util_alloc_zeroed_array(LE16(record->id) + 1, CONVERSE_FILE, 0x298);
                    memset(states, 0, LE16(record->id) + 1);
                    if (sit->states != 0) {
                        memcpy(states, sit->states, sit->response_count);
                        util_free(sit->states);
                    }
                    sit->states = states;
                    sit->response_count = LE16(record->id) + 1;
                }
                if (first != 0)
                    sit->states[LE16(record->id)] = record->state;
                Response *response = (Response *)util_alloc_zeroed(sizeof(Response), CONVERSE_FILE, 0x2a6);
                response->id = LE16(record->id);
                response->text = (char *)util_alloc_zeroed_array(strlen(record->text) + 1, CONVERSE_FILE, 0x2a8);
                strcpy(response->text, record->text);
                response->voice = record->voice;
                FILE_NUMBERS(&response->voice, sizeof(ConvVoice), CONV_VOICE_FIELDS);
                response->who = 0;
                response->unused_who_value = LE16(record->unused_who_value);
                response->next_situation = LE16(record->next_situation);
                response->disables = 0;
                response->sets = 0;
                response->enables = 0;
                response->locks = 0;
                response->results = 0;
                response->responder = LE32(record->responder);
                response->unused_responder_value = LE16(record->unused_responder_value);
                response->texts = 0;
                response->next = conv->situations[situation].responses;
                conv->situations[situation].responses = response;
                p += size;
                break;
            }
            case CONV_WHOCANSAY:
                for (;;) {
                    size = NEXT_SHORT(p);
                    int *who = (int *)p;
                    if (LE32(*who) == SPEAKER_ANY) {
                        conv->situations[situation]; /* the original computes this index and discards it */
                        conv->situations[situation].responses->who = -1;
                    }
                    else
                        conv->situations[situation].responses->who |= 1 << LE32(*who);
                    p += size;
                    if (LE16(*(short *)p) == CONV_END) {
                        NEXT_SHORT(p);
                        break;
                    }
                    if (NEXT_SHORT(p) != CONV_WHOCANSAY) {
                        converse_fatal("Confused whocansay", 0x2d2);
                    }
                }
                break;
            case CONV_DISABLE:
            case CONV_SET:
            case CONV_ENABLE:
            case CONV_LOCK: {
                int kind = LE16(((short *)p)[-1]);
                for (;;) {
                    size = NEXT_SHORT(p);
                    short *record = (short *)p;
                    ChangeAct *act = (ChangeAct *)util_alloc_zeroed(sizeof(ChangeAct), CONVERSE_FILE, 0x2e4);
                    act->situation = LE16(record[0]);
                    act->response = LE16(record[1]);
                    act->next = 0;
                    switch (kind) {
                    case CONV_DISABLE:
                        act->next = conv->situations[situation].responses->disables;
                        conv->situations[situation].responses->disables = act;
                        break;
                    case CONV_SET:
                        act->next = conv->situations[situation].responses->sets;
                        conv->situations[situation].responses->sets = act;
                        break;
                    case CONV_ENABLE:
                        act->next = conv->situations[situation].responses->enables;
                        conv->situations[situation].responses->enables = act;
                        break;
                    case CONV_LOCK:
                        act->next = conv->situations[situation].responses->locks;
                        conv->situations[situation].responses->locks = act;
                        break;
                    }
                    p += size;
                    if (LE16(*(short *)p) == CONV_END) {
                        NEXT_SHORT(p);
                        break;
                    }
                    if (NEXT_SHORT(p) != kind) {
                        converse_fatal("Confused changeact", 0x303);
                    }
                }
                break;
            }
            case CONV_RESULT:
                conv->situations[situation].responses->results = loader_read_entry_list(&p);
                break;
            case CONV_TEXT:
                for (;;) {
                    size = NEXT_SHORT(p);
                    TextRecord *record = (TextRecord *)p;
                    ConvText *text = (ConvText *)util_alloc_zeroed(sizeof(ConvText), CONVERSE_FILE, 0x315);
                    text->text = (char *)util_alloc_zeroed_array(strlen(record->text) + 1, CONVERSE_FILE, 0x316);
                    strcpy(text->text, record->text);
                    text->voice = record->voice;
                    FILE_NUMBERS(&text->voice, sizeof(ConvVoice), CONV_VOICE_FIELDS);
                    text->next = 0;
                    ConvText **link = &conv->situations[situation].responses->texts;
                    while (*link != 0)
                        link = &(*link)->next;
                    *link = text;
                    p += size;
                    if (LE16(*(short *)p) == CONV_END) {
                        NEXT_SHORT(p);
                        break;
                    }
                    if (NEXT_SHORT(p) != CONV_TEXT) {
                        converse_fatal("Confused textlist", 0x328);
                    }
                }
                break;
            case CONV_END:
                if (LE16(*(short *)p) == CONV_END || p >= end)
                    more = 0;
                break;
            default:
                converse_fatal("Unknown record", 0x330);
                break;
            }
        }
        resmgr_free(data);
    }
}

/** @brief Unloads a situation's responses.  The first time, moves the conversation's situations and response states into the shared
 *  tables, so that they persist and are saved.
 *  @note [asm] DOS 0x9c9fd, Mac 0x15e330. */
void converse_free_situation(Conversation *conv)
{
    Response *response;
    ConvSituation *sit;
    int i;

    if (conv->first_situation == -1) {
        conv->first_situation = g_situation_count;
        cpputils_grow_array((void **)&g_situations, &g_situation_capacity, conv->situation_count + g_situation_count, sizeof(ConvSituation), "Sitbuffer");
        memcpy(&g_situations[g_situation_count], conv->situations, conv->situation_count * sizeof(ConvSituation));
        util_free(conv->situations);
        conv->situations = &g_situations[g_situation_count];
        g_situation_count += conv->situation_count;
        for (i = 0; i < conv->situation_count; ++i) {
            sit = &conv->situations[i];
            sit->state_offset = g_state_count;
            if (sit->response_count) {
                cpputils_grow_array((void **)&g_response_states, &g_state_capacity, sit->response_count + g_state_count, 1, "action buffer");
                memcpy(g_response_states + g_state_count, sit->states, sit->response_count);
                util_free(sit->states);
                g_state_count += sit->response_count;
            }
            sit->states = 0;
        }
    }
    for (i = 0; i < conv->situation_count; ++i) {
        response = conv->situations[i].responses;
        while (response != 0) {
            ChangeAct *lists[4];
            int k;
            ChangeAct *act;

            if (response->text != 0)
                util_free(response->text);
            lists[0] = response->disables;
            lists[1] = response->sets;
            lists[2] = response->enables;
            lists[3] = response->locks;
            for (k = 0; k < CHANGE_LISTS; ++k) {
                act = lists[k];
                while (act != 0) {
                    ChangeAct *next_act = act->next;
                    util_free(act);
                    act = next_act;
                }
            }
            if (response->results != 0)
                result_free_entry_list((ListNode *)response->results);
            ConvText *text = response->texts;
            while (text != 0) {
                if (text->text != 0)
                    util_free(text->text);
                ConvText *next_text = text->next;
                util_free(text);
                text = next_text;
            }
            Response *next_response = response->next;
            util_free(response);
            response = next_response;
        }
        conv->situations[i].responses = 0;
    }
}

/** @brief Loads a situation if needed, runs the conversation from it until it ends (when @p record is set), then unloads it.
 *  @note [asm] DOS 0x9ccb4, Mac 0x15e5ac.  With @p record clear it only makes sure the states are loaded. */
int converse_open_situation(Conversation *conv, int situation, int speaker, char run, int *first)
{
    int loaded;
    int start;

    loaded = 0;
    start = situation;
    if (conv->situation_count > 0) {
        if (run) {
            if (conv->situations[situation].responses != 0) {
                loaded = 0;
            } else {
                converse_load_situation(conv, 0);
                loaded = 1;
            }
        }
    } else {
        converse_load_situation(conv, 1);
        loaded = 1;
    }
    while (run) {
        situation = converse_run_situation(&conv, situation, speaker, first);
        if (situation < 0)
            run = 0;
    }
    if (loaded)
        converse_free_situation(conv);
    return 1;
}

/** @brief Applies a change-act to one response of a situation.
 *  @details Finds (or registers) the conversation, loads the situation's states without running it, and sets the response's
 *  state.  A response in state 4 (locked) is never changed.
 *  @note [asm] DOS 0x9cd76, Mac 0x15e698. */
void converse_apply_change_act(int world, int conversation, int situation, int response, int state)
{
    char ran;
    Conversation *conv;

    conv = converse_run(world, conversation, situation, 0, 0, &ran);
    if (conv->situation_count <= situation) {
        converse_fatal("Situation not found", 0x3c3);
    }
    if (conv->situations[situation].response_count <= response || response < 0) {
        trace("Bad ACTIONID (World %d, @%d,%d,%d\n", world, conversation, situation, response);
    } else if (conv->situations[situation].states[response] != RESPONSE_LOCKED) {
        conv->situations[situation].states[response] = state;
    }
}

/** @brief Closes the replay record being written and files it in the replay list, keeping the nine newest.
 *  @details Ends the record with 0xff 0xff and stores its length in its first dword.
 *  @note [asm] DOS 0x9ce64. */
void converse_replay_close()
{
    int *header;
    byte *end;
    ListNode *node;
    void *oldest;

    if (g_replay_record != 0) {
        cpputils_grow_array((void **)&g_replay_record, &g_replay_capacity, g_replay_used + REPLAY_END_BYTES, 1, "replay");
        end = g_replay_record + g_replay_used;
        end[0] = REPLAY_MARK;
        end[1] = REPLAY_MARK;
        g_replay_used += REPLAY_END_BYTES;
        header = (int *)g_replay_record;
        *header = g_replay_used;
        while ((node = lists_nth(g_replay_list, MOST_REPLAYS)) != 0) {
            oldest = node->data;
            g_replay_list = lists_remove(g_replay_list, oldest);
            mem_free(oldest, CONVERSE_FILE, 0x3ef);
        }
        g_replay_list = lists_push_front(g_replay_list, g_replay_record);
        g_replay_record = 0;
    }
}

/** @brief Starts a new replay record: a length dword followed by the lines.
 *  @note [asm] DOS 0x9cf54, Mac 0x15e8a0.  The argument is not used. */
void converse_replay_begin(int)
{
    g_replay_capacity = 0;
    g_replay_used = 0;
    g_replay_record = 0;
    cpputils_grow_array((void **)&g_replay_record, &g_replay_capacity, g_replay_used + REPLAY_LENGTH_BYTES, 1, "replay");
    g_replay_used = REPLAY_LENGTH_BYTES;
}

/** @brief Appends "speaker: text" to the replay record, as a 0x00 0xff marker and the string.
 *  @details With no record open, the line becomes a record of its own.  Does nothing while replay recording is off.
 *  @note [asm] DOS 0x9cfb2, Mac 0x15e8fc. */
void converse_replay_add_line(Object *speaker, char *text)
{
    byte *line;
    int length;

    if (g_replay_recording != 0) {
        length = strlen(speaker->name) + REPLAY_LINE_MARK_BYTES + SEPARATOR_LENGTH + strlen(text) + 1;
        if (g_replay_record == 0) {
            converse_replay_begin(1);
            cpputils_grow_array((void **)&g_replay_record, &g_replay_capacity, g_replay_used + length, 1, "replay");
            line = g_replay_record + g_replay_used;
            line[0] = 0;
            line[1] = REPLAY_MARK;
            sprintf((char *)g_replay_record + g_replay_used + 2, "%s: %s", speaker->name, text);
            g_replay_used += length;
            converse_replay_close();
        } else {
            cpputils_grow_array((void **)&g_replay_record, &g_replay_capacity, g_replay_used + length, 1, "replay");
            line = g_replay_record + g_replay_used;
            line[0] = 0;
            line[1] = REPLAY_MARK;
            sprintf((char *)g_replay_record + g_replay_used + 2, "%s: %s", speaker->name, text);
            g_replay_used += length;
        }
    }
}

/** @brief Runs (or, with @p record clear, only finds) a conversation from a situation.
 *  @details Registers the conversation the first time.  With @p record set and no conversation already running, the lines are
 *  recorded for the replay list and the speaker is turned back to its idle animation afterwards.  World 0 means the bridge (0x5f).
 *  @param ran set to 1, or to 0 when nothing was said.
 *  @return the conversation's entry (it can move whenever the table grows).
 *  @note [asm] DOS 0x9d0fc, Mac 0x15ea50. */
Conversation *converse_run(int world, int conversation, int situation, int speaker, char record, char *ran)
{
    Conversation *conv;
    int i;
    int was_active;
    int first;

    first = 1;
    if (world == 0)
        world = WORLD_ENTERPRISE;
    was_active = g_converse_active;
    if (record && g_converse_active == 0) {
        g_turned_sprite = 0;
        g_talk_animation = -1;
        g_idle_animation = -1;
        g_turned_idle = -1;
        converse_replay_begin(1);
    }
    g_converse_active = 1;
    for (i = 0; i < g_conversation_capacity; ++i) {
        if (g_conversations[i].world == world && g_conversations[i].id == conversation)
            break;
    }
    if (i == g_conversation_capacity) {
        cpputils_grow_array((void **)&g_conversations, &g_conversation_capacity, g_conversation_count + 1, sizeof(Conversation), "conv buffer");
        conv = &g_conversations[g_conversation_count];
        conv->world = world;
        conv->id = conversation;
        conv->situation_count = 0;
        conv->first_situation = -1;
        conv->situations = 0;
        g_conversation_count++;
    } else {
        conv = &g_conversations[i];
        CONV_LINK(conv, situation);
    }
    converse_open_situation(conv, situation, speaker, record, &first);
    g_converse_active = was_active;
    *ran = 1;
    if (record) {
        if (g_converse_active == 0) {
            if (g_replay_used == REPLAY_LENGTH_BYTES) {   /* no line was recorded */
                mem_free(g_replay_record, CONVERSE_FILE, 0x45a);
                g_replay_record = 0;
                *ran = 0;
            } else {
                converse_replay_close();
            }
            if (g_turned_sprite != 0 && g_turned_idle != -1) {
                g_turned_sprite->set_animation(g_turned_idle);
                if (g_turned_idle > ANIMATION_GROUP - 1) {
                    if (g_turned_sprite != 0 && (g_turned_sprite->get_flags() & SPRITE_SHOWN)) {
                        while (g_turned_sprite->get_animation() == g_turned_idle) {
                            newwins_run_window_events(g_turned_sprite, RUN_ONCE_SPRITES_3);
                            screen_update_frame();
                        }
                    }
                }
                g_turned_sprite = 0;
                g_talk_animation = -1;
                g_idle_animation = -1;
                g_turned_idle = -1;
            }
            g_sprite_table.update_all(SPRITES_FACE_PATH);
        }
    }
    for (i = 0; i < g_conversation_capacity; ++i) {
        if (g_conversations[i].world == world && g_conversations[i].id == conversation)
            break;
    }
    conv = &g_conversations[i];
    CONV_LINK(conv, situation);
    return conv;
}

/** @brief Frees every replay record and forgets the last voices.
 *  @note [asm] DOS 0x9d470. */
void converse_replay_free_all()
{
    converse_replay_close();
    lists_free(g_replay_list, (ListRelease)mem_free);
    g_replay_list = 0;
    *g_last_voices[0] = 0;
    *g_last_voices[1] = 0;
    *g_last_voices[2] = 0;
}

/** @brief Replays the last three voice files, newest last (Backspace).  A key press skips the rest of a line.
 *  @note [asm] DOS 0x9d4bc. */
void converse_replay_last_voices()
{
    int i;
    AudioSample *sample;

    for (i = 2; i >= 0; i -= 1) {
        if (*g_last_voices[i]) {
            if (resmgr_exists(g_last_voices[i])) {
                sample = sound_open_stream(0, g_last_voices[i], 0, 0, g_sound_volume);
                if (sample != 0) {
                    do {
                        if (!sound_is_playing(sample))
                            break;
                        newwins_run_window_events(&g_main_window, RUN_ONCE_SPRITES_6);
                        screen_update_frame();
                    } while (key_read() == 0);
                    sound_free_sample(sample);
                }
            }
        }
    }
}

/** @brief Appends a line and a newline to a growing text buffer.
 *  @note [asm] DOS 0x9d57c, Mac 0x15ef54. */
void converse_copy_response_text(char *text, char **buffer, int *used, int *capacity)
{
    int length;
    int unused;

    unused = 0;
    length = strlen(text);
    cpputils_grow_array((void **)buffer, capacity, *used + length + REPLAY_TEXT_SPARE, 1, "rep buffer");
    strcat(*buffer, text);
    strcat(*buffer, "\n");
    *used += length + 1;
}

/** @brief Builds the text of replay record @p index (0 is the newest): one "speaker: line" per line, the player's choice lines
 *  and the replies, reloading each line's conversation to find its text.
 *  @return a buffer the caller frees, or 0 when there is no such record.
 *  @note [asm] DOS 0x9d5f6, Mac 0x15f00c.  Formerly `converse_replay_text`: "Chorus" is the speaker name used when the choice
 *  line was not said by a crew member. */
char *converse_replay_text(int index)
{
    ListNode *node;
    int capacity;
    int used;
    Response *response;
    ConvText *text;
    char *buffer;
    signed char *p;

    buffer = 0;
    capacity = 0;
    used = 0;
    if (g_replay_list != 0) {
        node = lists_nth(g_replay_list, index);
        if (node == 0)
            return 0;
        Conversation conv;
        conv.world = -1;
        conv.id = -1;
        p = (signed char *)node->data + REPLAY_LENGTH_BYTES;
        while (*p != -1) {
            if (p[1] == -1) {
                converse_copy_response_text((char *)p + 2, &buffer, &used, &capacity);
                p = p + 2 + strlen((char *)p + 2) + 1;
            } else {
                if (conv.id != p[1]) {
                    if (conv.world != -1)
                        converse_free_situation(&conv);
                    conv.world = p[0];
                    conv.id = p[1];
                    conv.situation_count = 0;
                    conv.situations = 0;
                    conv.first_situation = -1;
                    converse_load_situation(&conv, 0);
                }
                byte *entry = (byte *)p + 2;
                response = conv.situations[entry[0]].responses;
                while (response != 0) {
                    if (entry[1] == response->id) {
                        int pos;
                        char *q;
                        STRIP_VOICE_CODES(response->text, pos, q);
                        char name[200];
                        if (*response->text) {
                            sprintf(name, "%s:", entry[2] < CREW_IDS ? object_find(entry[2])->name : "Chorus");
                            converse_copy_response_text(name, &buffer, &used, &capacity);
                            buffer[used - 1] = ' ';
                            converse_copy_response_text(response->text, &buffer, &used, &capacity);
                        }
                        text = response->texts;
                        int k;
                        for (k = 0; k < entry[3]; ++k)
                            text = text->next;
                        if (*text->text) {
                            int who = response->responder;
                            if (who >= RESPONDER_CREW && who <= RESPONDER_AWAY_CREW)
                                who += -RESPONDER_CREW;
                            else if (who >= RESPONDER_AWAY_CREW && who <= RESPONDER_END)
                                who += -RESPONDER_AWAY_CREW;
                            Object *responder = object_find(who);
                            if (responder != 0)
                                sprintf(name, "%s:", responder->name);
                            else
                                name[0] = 0;
                            converse_copy_response_text(name, &buffer, &used, &capacity);
                            buffer[used - 1] = ' ';
                            converse_copy_response_text(text->text, &buffer, &used, &capacity);
                        }
                        break;
                    }
                    response = response->next;
                }
                p += REPLAY_LINE_BYTES;
            }
        }
        if (conv.world != -1)
            converse_free_situation(&conv);
    }
    if (buffer) {
        /* The original tests buffer here and branches nowhere (an empty or compiled-out statement). */
    }
    return buffer;
}

/** @brief Saves (mode 0) or loads the conversation tables, the replay records and the last three voice names (save block 4).
 *  @return 0, or -1 when the block's version byte is not 0.
 *  @note [asm] DOS 0x9d98f, Mac 0x15f394. */
int saveio_conversations(FILE *file, int mode)
{
    ListNode *node;
    int i;

    if (mode != 0) {
        if (fgetc(file))
            return -1;
        if (g_response_states != 0)
            MEM_FREE_NO_RESULT(g_response_states, CONVERSE_FILE, 0x52e);
        g_response_states = 0;
        g_state_capacity = 0;
        g_state_count = 0;
        if (g_situations != 0)
            MEM_FREE_NO_RESULT(g_situations, CONVERSE_FILE, 0x534);
        g_situations = 0;
        g_situation_capacity = 0;
        g_situation_count = 0;
        if (g_conversations != 0)
            MEM_FREE_NO_RESULT(g_conversations, CONVERSE_FILE, 0x53a);
        g_conversations = 0;
        g_conversation_capacity = 0;
        g_conversation_count = 0;
        record_read(&g_conversation_count, sizeof(g_conversation_count), 1, file);
        record_read(&g_conversation_capacity, sizeof(g_conversation_capacity), 1, file);
        record_read(&g_situation_count, sizeof(g_situation_count), 1, file);
        record_read(&g_situation_capacity, sizeof(g_situation_capacity), 1, file);
        record_read(&g_state_count, sizeof(g_state_count), 1, file);
        record_read(&g_state_capacity, sizeof(g_state_capacity), 1, file);
        if (g_conversation_capacity != 0) {
            g_conversations = (Conversation *)mem_alloc(g_conversation_capacity * sizeof(Conversation), "convmem", CONVERSE_FILE, 0x547);
            if (g_conversations == 0) {
                converse_fatal("no mem", 0x548);
            }
            record_read(g_conversations, g_conversation_count, sizeof(Conversation), file);
            for (i = 0; i < g_conversation_count; ++i)
                g_conversations[i].situations = g_situations + g_conversations[i].first_situation;
        }
        if (g_situation_capacity != 0) {
            g_situations = (ConvSituation *)mem_alloc(g_situation_capacity * sizeof(ConvSituation), "sitmem", CONVERSE_FILE, 0x551);
            if (g_situations == 0) {
                converse_fatal("no mem", 0x552);
            }
            record_read(g_situations, g_situation_count, sizeof(ConvSituation), file);
        }
        if (g_state_capacity != 0) {
            g_response_states = (signed char *)mem_alloc(g_state_capacity, "actmem", CONVERSE_FILE, 0x557);
            if (g_response_states == 0) {
                converse_fatal("no mem", 0x558);
            }
            record_read(g_response_states, g_state_count, 1, file);
        }
        if (g_situations != 0 && g_state_capacity != 0) {
            for (i = 0; i < g_situation_count; ++i)
                g_situations[i].states = g_response_states + g_situations[i].state_offset;
        }
        lists_free(g_replay_list, (ListRelease)mem_free);
        g_replay_list = 0;
        record_read(&i, sizeof(i), 1, file);
        while (i--) {
            int length;
            void *record;

            record_read(&length, sizeof(length), 1, file);
            record = mem_alloc(length, "replay", CONVERSE_FILE, 0x56a);
            if (record == 0) {
                converse_fatal("no mem", 0x56b);
            }
            record_read_as(record, length, 1, file, "i b*");
            g_replay_list = lists_append(g_replay_list, record);
        }
        for (i = 0; i < LAST_VOICES; ++i)
            record_read(g_last_voices[i], VOICE_NAME_SIZE, 1, file);
    } else {
        fputc(0, file);
        record_write(&g_conversation_count, sizeof(g_conversation_count), 1, file);
        record_write(&g_conversation_capacity, sizeof(g_conversation_capacity), 1, file);
        record_write(&g_situation_count, sizeof(g_situation_count), 1, file);
        record_write(&g_situation_capacity, sizeof(g_situation_capacity), 1, file);
        record_write(&g_state_count, sizeof(g_state_count), 1, file);
        record_write(&g_state_capacity, sizeof(g_state_capacity), 1, file);
        record_write(g_conversations, g_conversation_count, sizeof(Conversation), file);
        record_write(g_situations, g_situation_count, sizeof(ConvSituation), file);
        record_write(g_response_states, g_state_count, 1, file);
        i = lists_count(g_replay_list);
        record_write(&i, sizeof(i), 1, file);
        for (node = g_replay_list; node != 0; node = node->next) {
            int length;
            int *record;

            record = (int *)node->data;
            length = *record;
            record_write(&length, sizeof(length), 1, file);
            record_write_as(node->data, length, 1, file, "i b*");
        }
        for (i = 0; i < LAST_VOICES; ++i)
            record_write(g_last_voices[i], VOICE_NAME_SIZE, 1, file);
    }
    return 0;
}

/** Tags of the globals save block. */
enum {
    GLOBAL_CHOICE_POSITION = 0, GLOBAL_BUBBLE_POSITION = 1, GLOBAL_UNUSED = 2, GLOBAL_ASTRO_UPDATED = 3,
    GLOBAL_WARP_VIDEO = 4, GLOBAL_PHASER_SETTING = 5, GLOBAL_END = -1
};

/** @brief Saves (mode 0) or loads the tagged globals (save block 8): the window positions, the astrogation and warp-out video
 *  state and the phaser setting.
 *  @note [asm] DOS 0x9e025. */
int saveio_globals(FILE *file, int mode)
{
    int tag;

    if (mode != 0) {
        for (;;) {
            record_read(&tag, sizeof(tag), 1, file);
            if (tag == GLOBAL_END)
                break;
            switch (tag) {
            case GLOBAL_CHOICE_POSITION:
                record_read(&g_choice_position, sizeof(g_choice_position), 1, file);
                break;
            case GLOBAL_BUBBLE_POSITION:
                record_read(&g_bubble_position, sizeof(g_bubble_position), 1, file);
                break;
            case GLOBAL_UNUSED:
                record_read(&g_saved_hail, sizeof(g_saved_hail), 1, file);
                break;
            case GLOBAL_ASTRO_UPDATED:
                record_read(&g_course_pending, sizeof(g_course_pending), 1, file);
                break;
            case GLOBAL_WARP_VIDEO:
                record_read(&g_departure_movie, 1, 1, file);
                break;
            case GLOBAL_PHASER_SETTING:
                record_read(&g_away_phaser_row, sizeof(g_away_phaser_row), 1, file);
                break;
            }
        }
    } else {
        tag = GLOBAL_CHOICE_POSITION;
        record_write(&tag, sizeof(tag), 1, file);
        record_write(&g_choice_position, sizeof(g_choice_position), 1, file);
        tag = GLOBAL_BUBBLE_POSITION;
        record_write(&tag, sizeof(tag), 1, file);
        record_write(&g_bubble_position, sizeof(g_bubble_position), 1, file);
        tag = GLOBAL_UNUSED;
        record_write(&tag, sizeof(tag), 1, file);
        record_write(&g_saved_hail, sizeof(g_saved_hail), 1, file);
        tag = GLOBAL_ASTRO_UPDATED;
        record_write(&tag, sizeof(tag), 1, file);
        record_write(&g_course_pending, sizeof(g_course_pending), 1, file);
        tag = GLOBAL_WARP_VIDEO;
        record_write(&tag, sizeof(tag), 1, file);
        record_write(&g_departure_movie, 1, 1, file);
        tag = GLOBAL_PHASER_SETTING;
        record_write(&tag, sizeof(tag), 1, file);
        record_write(&g_away_phaser_row, sizeof(g_away_phaser_row), 1, file);
        tag = GLOBAL_END;
        record_write(&tag, sizeof(tag), 1, file);
    }
    return 0;
}

/* ---- the globals that this module owns ---- */
int g_talk_animation = -1;
int g_idle_animation = -1;
static char last_voice_names[3][VOICE_NAME_SIZE];   /**< 0x2114f4 */
char *g_last_voices[3] = {last_voice_names[0], last_voice_names[1], last_voice_names[2]};
int g_replay_recording = 1;
int g_converse_active;
Sprite *g_turned_sprite;
int g_turned_idle;
int g_replay_capacity;
int g_replay_used;
byte *g_replay_record;
ListNode *g_replay_list;
int g_state_capacity;
int g_state_count;
signed char *g_response_states;
int g_situation_capacity;
int g_situation_count;
ConvSituation *g_situations;
int g_conversation_capacity;
int g_conversation_count;
Conversation *g_conversations;
SavedHail g_saved_hail;
