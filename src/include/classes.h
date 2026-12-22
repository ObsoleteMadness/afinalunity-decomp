/** @file classes.h
 *  @brief C++ classes of STTNG.OVL recovered by tools/re/ReconstructClasses.java (names = allocator tags or tools/re/classes.txt). */
#ifndef STTNG_CLASSES_H
#define STTNG_CLASSES_H
class AlterR;
class BeamR;
class Board;
class Button;
class CTX;
class Camera;
class Chain;
class ChoiceR;
class Combat;
class CommR;
class CommandR;
class Cond;
class ConvR;
class Damage;
class Delay;
class Desc;
class Doab;
class EngEnv;
class FIELD;
class Fract;
class GeneralR;
class ListNode;
class MENU;
class MajorOrd;
class Menu;
class OBJECT;
class OBJLIST;
class Object;
class POOL;
class PObj;
class PathR;
class PhaserData;
class PlanetR;
class ReactR;
class SCRIPT;
struct CombatShip;
class SHIPUNIT;
class ScreenR;
class SndPtr;
class SpcEnv;
class SpriteSound;
class T3DANIM;
class TriggerR;
class WinDATA;
class WinPOOL;
class WinSCREEN;
class WinWINDOW;
class WorldObj;
#include "types.h"
#pragma pack(1)

/** @brief Allocator tag: alterR. sizeof = 0xc4. Globals: [] */
/* AlterR (0xc4 bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: beamR. sizeof = 0x58. Globals: [] */
/* BeamR (0x58 bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: board. sizeof = 0xb4. Globals: [] */
class Board {   /* 0xb4 bytes */
public:
    unsigned char reserved_00[0xb4];
};

/** @brief Allocator tag: Button. sizeof = 0x10. Globals: [] */
class Button {   /* 0x10 bytes */
public:
    unsigned char reserved_00[0x10];
};

/** @brief Allocator tag: CTX. sizeof = 0x18. Globals: [] */
class CTX {   /* 0x18 bytes */
public:
    unsigned char reserved_00[0x18];
};

/* Camera: see combat.h. */

/** @brief Allocator tag: chain. sizeof = 0xc. Globals: [] */
class Chain {   /* 0xc bytes */
public:
    unsigned char reserved_00[0xc];
};

/** @brief Allocator tag: choiceR. sizeof = 0xac. Globals: [] */
/* ChoiceR (0xac bytes): see its own header; only pointers to it are used here. */

/* Combat: see combat.h. */

/** @brief Allocator tag: commR. sizeof = 0x20. Globals: [] */
/* CommR (0x20 bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: commandR. sizeof = 0x28. Globals: [] */
/* CommandR (0x28 bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: cond. sizeof = 0xd0. Globals: [] */
/* Cond (0xd0 bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: convR. sizeof = 0x20. Globals: [] */
/* ConvR (0x20 bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: Damage. sizeof = 0x10. Globals: [] */
class Damage {   /* 0x10 bytes */
public:
    int count;                         /**< +0x00 */
    void **good_textures;              /**< +0x04 */
    void **bad_textures;               /**< +0x08 */
    void **texture_pointers;           /**< +0x0c */
};

/** @brief Allocator tag: delay. sizeof = 0xc. Globals: [] */
class Delay {   /* 0xc bytes */
public:
    unsigned char reserved_00[0xc];
};

/** @brief Allocator tag: desc. sizeof = 0xb4. Globals: [] */
class Desc {   /* 0xb4 bytes */
public:
    unsigned char reserved_00[0xb4];
};

/** @brief Allocator tag: doab. sizeof = 0x8. Globals: [00210088] */
class Doab {   /* 0x8 bytes */
public:
    int text;                          /**< +0x00 */
    unsigned char next;                /**< +0x04 */
    unsigned char reserved_05[0x3];
};

/** @brief Allocator tag: EngEnv. sizeof = 0xcc. Globals: [] */
class EngEnv {   /* 0xcc bytes */
public:
    unsigned char reserved_00[0x84];
    unsigned char images;              /**< +0x84 */
    unsigned char reserved_85[0x3];
    unsigned char panel_change_sound;  /**< +0x88 */
    unsigned char reserved_89[0x23];
    unsigned char delegate_on;         /**< +0xac */
    unsigned char reserved_ad[0x1f];
};

/** @brief Allocator tag: FIELD. sizeof = 0x54. Globals: [] */
class FIELD {   /* 0x54 bytes */
public:
    unsigned char reserved_00[0x54];
};

/** @brief Allocator tag: fract. sizeof = 0xf0. Globals: [] */
class Fract {   /* 0xf0 bytes */
public:
    unsigned char reserved_00[0xf0];
};

/** @brief Allocator tag: generalR. sizeof = 0x1c. Globals: [] */
/* GeneralR (0x1c bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tags: (named in classes.txt). sizeof = 0xc. Globals: [] */
class ListNode {   /* 0xc bytes */
public:
    void *data;                        /**< +0x00 */
    unsigned char previous;                  /**< +0x04 (first byte) the list code keeps the previous node here; the transporter lists a sprite or slot */
    unsigned char reserved_05[0x3];
    ListNode *next;                    /**< +0x08 */
};

/** @brief Allocator tag: MENU. sizeof = 0x20. Globals: [] */
class MENU {   /* 0x20 bytes */
public:
    unsigned char reserved_00[0x20];
};

/** @brief Allocator tag: MajorOrd. sizeof = 0x18. Globals: [] */
class MajorOrd {   /* 0x18 bytes */
public:
    unsigned char reserved_00[0x18];
};

/** @brief Allocator tag: Menu. sizeof = 0x10. Globals: [002113c8] */
class Menu {   /* 0x358 bytes */
public:
    void *data;                        /**< +0x00 */
    unsigned char previous;            /**< +0x04 */
    unsigned char reserved_05[0x3];
    Menu *next;                        /**< +0x08 */
    unsigned char reserved_0c[0x34c];
};

/** @brief Allocator tag: OBJECT. sizeof = 0x7c. Globals: [] */
class OBJECT {   /* 0x7c bytes */
public:
    unsigned char reserved_00[0x7c];
};

/** @brief Allocator tag: OBJLIST. sizeof = 0x68. Globals: [] */
class OBJLIST {   /* 0x68 bytes */
public:
    unsigned char reserved_00[0x68];
};

/** @brief Allocator tag: object. sizeof = 0x108. Globals: [] */
class Object {   /* 0x108 bytes */
public:
    unsigned char *id;                 /**< +0x00 */
    unsigned char flags;               /**< +0x04 */
    unsigned char flagsHi;             /**< +0x05 */
    unsigned char reserved_06[0x2];
    unsigned char state;               /**< +0x08 */
    unsigned char reserved_09;
    short layer;                       /**< +0x0a */
    short anim;                        /**< +0x0c */
    short spriteId;                    /**< +0x0e */
    int x;                             /**< +0x10 */
    int y;                             /**< +0x14 */
    int z;                             /**< +0x18 */
    int universeX;                     /**< +0x1c */
    int universeY;                     /**< +0x20 */
    int universeZ;                     /**< +0x24 */
    unsigned char reserved_28[0x4];
    int unused_2c;                     /**< +0x2c */
    unsigned char screen;              /**< +0x30 */
    unsigned char reserved_31[0x3];
    int voiceId;                       /**< +0x34 */
    int voiceGroup;                    /**< +0x38 */
    unsigned char reserved_3c[0x2];
    short width;                       /**< +0x3e */
    short height;                      /**< +0x40 */
    unsigned char reserved_42[0x2];
    PhaserData *phaser;                /**< +0x44 */
    char name[20];                     /**< +0x48 */
    char talk[100];                    /**< +0x5c */
    unsigned char reserved_c0[0x4];
    unsigned long region;              /**< +0xc4 */
    unsigned char reserved_c8;
    unsigned char walkType;            /**< +0xc9 */
    unsigned char reserved_ca[0x2];
    unsigned long transition;          /**< +0xcc */
    short skills;                      /**< +0xd0 */
    short timer;                       /**< +0xd2 */
    void *descriptions;                /**< +0xd4 */
    void *useEntries;                  /**< +0xd8 */
    void *getEntries;                  /**< +0xdc */
    void *lookEntries;                 /**< +0xe0 */
    void *timerEntries;                /**< +0xe4 */
    void *sprite;                      /**< +0xe8 */
    unsigned char reserved_ec[0x14];
    int timerDeadline;                 /**< +0x100 */
    unsigned char dirty;               /**< +0x104 */
    unsigned char reserved_105[0x3];
};

/** @brief Allocator tag: POOL. sizeof = 0x3b1. Globals: [] */
class POOL {   /* 0x3b1 bytes */
public:
    unsigned char reserved_00[0x3b1];
};

/** @brief Allocator tag: p->obj. sizeof = 0x7c. Globals: [] */
class PObj {   /* 0x7c bytes */
public:
    unsigned char reserved_00[0x7c];
};

/** @brief Allocator tag: pathR. sizeof = 0x11c. Globals: [] */
/* PathR (0x11c bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: PhaserData. sizeof = 0x28. Globals: [] */
class PhaserData {   /* 0x28 unsigned chars */
public:
    unsigned long id;
    unsigned short unused_04;
    signed char max_health;        /**< +0x06 the full strength: compared bytewise with health by object_perform_action [asm] 0xa97f7 */
    signed char health;        /**< +0x07 compared signed with stun_health by result_reaction [asm] */
    unsigned char initial_stun_health;
    signed char stun_health;        /**< +0x09 */
    unsigned char stunned, unused_0b;
    signed char gtp_max_setting;        /**< +0x0c signed [asm] 0xa9576 */
    signed char damage_min_setting, gtp_min_setting;   /**< +0x0d signed [asm] 0xa95c3, 0xa96a4 */
    unsigned char reserved_0f;
    void *entries[3];
    unsigned long deadline_1c, deadline_20;
    int dirty;
};

/** @brief Allocator tag: planetR. sizeof = 0x24. Globals: [] */
/* PlanetR (0x24 bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: reactR. sizeof = 0x30. Globals: [] */
/* ReactR (0x30 bytes): see its own header; only pointers to it are used here. */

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
};

/* SHIPUNIT: see combat.h. */

/** @brief Allocator tag: screenR. sizeof = 0x48. Globals: [] */
/* ScreenR (0x48 bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: SndPtr. sizeof = 0x1c. Globals: [] */
class SndPtr {   /* 0x1c bytes */
public:
    unsigned char reserved_00[0x1c];
};

/** @brief Allocator tag: SpcEnv. sizeof = 0xac. Globals: [] */
class SpcEnv {   /* 0xac bytes */
public:
    unsigned char reserved_00[0xc];
    unsigned char art;                 /**< +0x0c */
    unsigned char reserved_0d[0x68];
    unsigned char delegate_on;         /**< +0x75 */
    unsigned char reserved_76[0x2];
    unsigned char pictures;            /**< +0x78 */
    unsigned char reserved_79[0x3];
    unsigned char tabs;                /**< +0x7c */
    unsigned char reserved_7d[0x3];
    unsigned char unused_80;           /**< +0x80 */
    unsigned char reserved_81[0x3];
    unsigned char scanner_rows;        /**< +0x84 */
    unsigned char reserved_85[0x3];
    unsigned char gauges;              /**< +0x88 */
    unsigned char reserved_89[0x3];
    unsigned char buttons;             /**< +0x8c */
    unsigned char reserved_8d[0x3];
    unsigned char lights;              /**< +0x90 */
    unsigned char reserved_91[0x3];
    unsigned char cyclers;             /**< +0x94 */
    unsigned char reserved_95[0x3];
    unsigned char scanner;             /**< +0x98 */
    unsigned char reserved_99[0xf];
    unsigned char unused_a8;           /**< +0xa8 */
    unsigned char reserved_a9[0x3];
};

/** @brief Allocator tag: sprite sound. sizeof = 0x88. Globals: [] */
class SpriteSound {   /* 0x88 bytes */
public:
    unsigned char reserved_00[0x88];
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
};

/** @brief Allocator tag: triggerR. sizeof = 0x1c. Globals: [] */
/* TriggerR (0x1c bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: winDATA. sizeof = 0xc. Globals: [] */
class WinDATA {   /* 0xc bytes */
public:
    unsigned char reserved_00[0xc];
};

/** @brief Allocator tag: winPOOL. sizeof = 0x400. Globals: [] */
class WinPOOL {   /* 0x400 bytes */
public:
    unsigned char reserved_00[0x400];
};

/** @brief Allocator tag: winSCREEN. sizeof = 0x8. Globals: [0020fc58] */
class WinSCREEN {   /* 0x8 bytes */
public:
    unsigned char reserved_00[0x8];
};

/** @brief Allocator tag: winWINDOW. sizeof = 0x58. Globals: [] */
class WinWINDOW {   /* 0x58 bytes */
public:
    unsigned char reserved_00[0x34];
    int active;                        /**< +0x34 */
    unsigned char reserved_38[0x4];
    unsigned char minimized;           /**< +0x3c */
    unsigned char reserved_3d[0x1b];
};

/** @brief Allocator tag: WorldObj. sizeof = 0xec. Globals: [002115b8] */
class WorldObj {   /* 0xec bytes */
public:
    unsigned char flag0;               /**< +0x00 */
    unsigned char reserved_01[0x3];
    unsigned long teamLeadId;          /**< +0x04 */
    unsigned long selectedId;          /**< +0x08 */
    Object *teamLead;                  /**< +0x0c */
    Object *selected;                  /**< +0x10 */
    unsigned char reserved_14[0xc];
    int screen;                        /**< +0x20 */
    int world;                         /**< +0x24 */
    int nextEntrance;                  /**< +0x28 */
    int entrance;                      /**< +0x2c */
    int beamScreen;                    /**< +0x30 */
    int beamWorld;                     /**< +0x34 */
    int beamEntrance;                  /**< +0x38 */
    unsigned char reserved_3c[0x38];
    void *crewAboard;                  /**< +0x74 */
    void *stunnedCrew;                 /**< +0x78 */
    void *awayTeam;                    /**< +0x7c */
    void *inventory;                   /**< +0x80 */
    void *shipInventory;               /**< +0x84 */
    void *actionSquares;               /**< +0x88 */
    void *stunned;                     /**< +0x8c */
    unsigned char reserved_90[0x10];
    unsigned char scaledObjects;       /**< +0xa0 */
    unsigned char reserved_a1[0x3];
    void *originalTeam;                /**< +0xa4 */
    void *timedObjects;                /**< +0xa8 */
    unsigned char reserved_ac[0x24];
    unsigned char screens;             /**< +0xd0 */
    unsigned char reserved_d1[0x3];
    unsigned char screenData;          /**< +0xd4 */
    unsigned char reserved_d5[0x7];
    unsigned char advice;              /**< +0xdc */
    unsigned char reserved_dd[0x3];
    unsigned char adviceLength;        /**< +0xe0 */
    unsigned char reserved_e1[0x3];
    unsigned char hintLevel;           /**< +0xe4 */
    unsigned char reserved_e5[0x3];
    void *textLog;                     /**< +0xe8 */
};

#pragma pack()
#include "combat.h"
#endif /* STTNG_CLASSES_H */
