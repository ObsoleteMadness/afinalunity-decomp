/** @file classes.h
 *  @brief C++ classes of STTNG.OVL recovered by tools/re/ReconstructClasses.java (names = allocator tags or tools/re/classes.txt). */
#ifndef STTNG_CLASSES_H
#define STTNG_CLASSES_H
class AlterR;
class BeamR;
class CTX;
class Camera;
class ChoiceR;
class Combat;
class CommR;
class CommandR;
class Cond;
class ConvR;
class Damage;
class Desc;
class Doab;
class EngEnv;
class GeneralR;
class MajorOrd;
class PathR;
class PlanetR;
class ReactR;
class SCRIPT;
struct CombatShip;
class SHIPUNIT;
class ScreenR;
class SpcEnv;
class SpriteSound;
class T3DANIM;
class TriggerR;
struct MonoWindow;
#include "types.h"
#include "lists.h"
#include "object.h"
#include "newwins.h"
struct DosSample;
struct MonoWindow;
struct MonoScreen;
#pragma pack(1)

/** @brief Allocator tag: Damage. sizeof = 0x10. Globals: [] */
class Damage {   /* 0x10 bytes */
public:
    int count;                         /**< +0x00 */
    void **good_textures;              /**< +0x04 */
    void **bad_textures;               /**< +0x08 */
    void **texture_pointers;           /**< +0x0c */
    void free_textures(char verbose);   /**< DOS 0x7af06: Restores swapped textures and frees a ship's damage-texture descriptor. */
};

/** @brief Allocator tag: doab. sizeof = 0x8. Globals: [00210088] */
class Doab {   /* 0x8 bytes */
public:
    int text;                          /**< +0x00 */
    unsigned char next;                /**< +0x04 */
    unsigned char reserved_05[0x3];
};

/** A loaded tactics script ("SCRIPT"): the file's image and where the interpreter is in it. */
class SCRIPT {   /* 0x70 bytes */
public:
    unsigned int size;                 /**< +0x00 */
    char *image;                       /**< +0x04 the file in memory; the first instruction is at +0x6b */
    char *end;                         /**< +0x08 */
    char *current;                     /**< +0x0c the instruction to run */
    int idle_page;                     /**< +0x10 where to go on when nothing runs */
    char *kernel;                      /**< +0x14 the page named "kernel", where delegation starts */
    char cached;                       /**< +0x18 the image belongs to another script */
    unsigned char reserved_19[3];
    int trace;                         /**< +0x1c print what it does on the mono monitor */
    int ship_slot;                     /**< +0x20 */
    CombatShip *ship;                  /**< +0x24 */
    int reserved_28;
    ListNode *queues[10];              /**< +0x2c the waiting WHEN statements; PUSH and POP change the queue */
    unsigned int queue;                /**< +0x54 */
    int running;                       /**< +0x58 it runs from the image, not from the queue */
    char name[0x10];                   /**< +0x5c */
    ListNode *returns;                 /**< +0x6c the addresses GOSUB comes back to */
    void release();   /**< DOS 0x7cf24: Frees a ship's tactics with its stacks and script. */
    void run_script();   /**< DOS 0x7d458:  */
    void delegate_control();   /**< DOS 0x7d55e: Restarts the tactics at the delegation page (kernel page). */
    void step_instruction();   /**< DOS 0x7d59e:  */
    void run_when_list();   /**< DOS 0x7d9b2:  */
    void run_when();   /**< DOS 0x7dd74:  */
    void push_return();   /**< DOS 0x7e0de:  */
    void reset_script();   /**< DOS 0x7e149: Empties the tactics stacks and returns to the first page. */
    void do_flush();   /**< DOS 0x7e28e:  */
    void do_idle();   /**< DOS 0x7e443:  */
    void do_user_branch(int *branch);   /**< DOS 0x7e500: Runs a branch chosen from the tactics menu; type 0x21 also pushes the return address. */
    void do_push();   /**< DOS 0x7e5d1:  */
    void do_return();   /**< DOS 0x7e66a:  */
    void do_pop();   /**< DOS 0x7e719: Tactics action: goes back to the previous event queue. */
    void do_switch();   /**< DOS 0x7f70c:  */
    void do_button();   /**< DOS 0x7f8a7:  */
    void do_goto();   /**< DOS 0x7facd:  */
    void do_gosub();   /**< DOS 0x7fb86:  */
};

/** @brief Allocator tag: 3DANIM. sizeof = 0x88. Globals: [] */
class T3DANIM {   /* 0x88 bytes */
public:
    int tag;                           /**< +0x00 "SPRT" */
    int frame_delay;                   /**< +0x04 */
    int next_tick;                     /**< +0x08 */
    int frame_count;                   /**< +0x0c */
    int frame;                         /**< +0x10 */
    unsigned int width;                /**< +0x14 */
    unsigned int height;               /**< +0x18 */
    unsigned int *frames[24];          /**< +0x1c the frames' pixels in the file */
    int *data;                         /**< +0x7c the file */
    unsigned int *data_end;            /**< +0x80 */
    unsigned char packed;              /**< +0x84 */
    unsigned char reserved_85[0x3];
    bool parse_frames();   /**< DOS 0x78830: Parses a loaded SPRT animation buffer into per-frame pointers and dimensions. */
};

#pragma pack()
#include "combat.h"
#endif /* STTNG_CLASSES_H */
