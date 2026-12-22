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

/** @brief Allocator tag: Camera. sizeof = 0x2c. Globals: [00211344] */
class Camera {   /* 0x2c bytes */
public:
    unsigned char reserved_00[0x4];
    unsigned char angle_x;             /**< +0x04 */
    unsigned char reserved_05[0x3];
    unsigned char angle_y;             /**< +0x08 */
    unsigned char reserved_09[0x3];
    unsigned char angle_z;             /**< +0x0c */
    unsigned char reserved_0d[0xf];
    unsigned char position_x;          /**< +0x1c */
    unsigned char reserved_1d[0x3];
    unsigned char position_y;          /**< +0x20 */
    unsigned char reserved_21[0x3];
    unsigned char position_z;          /**< +0x24 */
    unsigned char reserved_25[0x3];
    unsigned char current_shot;        /**< +0x28 */
    unsigned char reserved_29[0x3];
};

/** @brief Allocator tag: chain. sizeof = 0xc. Globals: [] */
class Chain {   /* 0xc bytes */
public:
    unsigned char reserved_00[0xc];
};

/** @brief Allocator tag: choiceR. sizeof = 0xac. Globals: [] */
/* ChoiceR (0xac bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: combat. sizeof = 0x40. Globals: [00211380] */
class Combat {   /* 0x40 bytes */
public:
    unsigned char ship_count;          /**< +0x00 */
    unsigned char reserved_01[0x3];
    unsigned char target;              /**< +0x04 */
    unsigned char reserved_05[0x3];
    unsigned char ship_slot;           /**< +0x08 */
    unsigned char reserved_09[0x3];
    unsigned char player;              /**< +0x0c */
    unsigned char reserved_0d[0x3];
    unsigned char ships;               /**< +0x10 */
    unsigned char reserved_11[0x3];
    unsigned char second_ship;         /**< +0x14 */
    unsigned char reserved_15[0x1b];
    unsigned char marker_40000;        /**< +0x30 */
    unsigned char reserved_31[0x3];
    unsigned char lead_marker;         /**< +0x34 */
    unsigned char reserved_35[0x3];
    unsigned char marker_20000;        /**< +0x38 */
    unsigned char reserved_39[0x3];
    unsigned char unused_3c;           /**< +0x3c */
    unsigned char reserved_3d[0x3];
};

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
    unsigned char count;               /**< +0x00 */
    unsigned char reserved_01[0x3];
    unsigned char good_textures;       /**< +0x04 */
    unsigned char reserved_05[0x3];
    unsigned char bad_textures;        /**< +0x08 */
    unsigned char reserved_09[0x3];
    unsigned char texture_pointers;    /**< +0x0c */
    unsigned char reserved_0d[0x3];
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
    static int univrtns_free_lines(...);  // 0x5f262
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
    static int mono_field_bind(...);  // 0x2ec73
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
    static int loader_read_entry(...);  // 0x9e2d1
};

/** @brief Allocator tag: Menu. sizeof = 0x10. Globals: [002113c8] */
class Menu {   /* 0x358 bytes */
public:
    void *data;                        /**< +0x00 */
    unsigned char previous;            /**< +0x04 */
    unsigned char reserved_05[0x3];
    Menu *next;                        /**< +0x08 */
    unsigned char reserved_0c[0x34c];
    static int string_to_upper(...);  // 0x167ea
    static int string_fit_width(...);  // 0x16824
    static int FvfMovie_destructor(...);  // 0x16a48
    static int fvf_open_file(...);  // 0x16aa8
    static int fvf_close_file(...);  // 0x16cd8
    static int fvf_read_ahead(...);  // 0x16cec
    static int resmgr_free(...);  // 0x21655
    static int sound_free_sample(...);  // 0x221b8
    static int sound_name(...);  // 0x2232c
    static int sounds_fill_playback_buffer(...);  // 0x22e70
    static int sounds_start_stream(...);  // 0x2322c
    static int util_free(...);  // 0x279d0
    static int lists_free_node(...);  // 0x2b1e3
    static int lists_push_front(...);  // 0x2b4c5
    static int lists_append(...);  // 0x2b4fa
    static int lists_free(...);  // 0x2b5fd
    static int lists_nth(...);  // 0x2b68e
    static int lists_count(...);  // 0x2b6da
    static int lists_remove(...);  // 0x2b76f
    static int lists_find_node(...);  // 0x2b80e
    static int lists_copy_node(...);  // 0x2b8a7
    static int image_to_masked_words(...);  // 0x33cdc
    static int text_pixel_width(...);  // 0x33d30
    static int lock_data_region(...);  // 0x359be
    static int unlock_data_region(...);  // 0x35a03
    static int screen_point_get_y(...);  // 0x42e10
    static int screen_point_get_x(...);  // 0x42e30
    static int computer_run(...);  // 0x55723
    static int computer_load_bitmaps(...);  // 0x559c8
    static int computer_free_bitmaps(...);  // 0x55ace
    static int computer_load_database(...);  // 0x55b4f
    static int computer_free_database(...);  // 0x55bf5
    static int computer_reset_list(...);  // 0x56011
    static int computer_draw_entry(...);  // 0x567b9
    static int computer_link_database(...);  // 0x57381
    static int computer_load_sounds(...);  // 0x57574
    static int computer_free_sounds(...);  // 0x575b9
    static int transprm_free_previews(...);  // 0x69673
    static int damage_unit_concussion(...);  // 0x6e572
    static int units_pick_random_target(...);  // 0x74897
    static int result_reaction_beam(...);  // 0xa5415
    static int object_unload(...);  // 0xa8ae4
    static int object_first_crew(...);  // 0xab0f9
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
    void *phaser;                      /**< +0x44 */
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
    static int awayteam_object_at(...);  // 0x37607
    static int awayteam_pick_object(...);  // 0x37778
    static int awayteam_describe_use(...);  // 0x378c4
    static int awayteam_walk_to(...);  // 0x3c405
    static int geoload_tactics_file(...);  // 0x96723
    static int result_alter_get_object(...);  // 0xa5193
    static int result_alter_drop_object(...);  // 0xa5235
    static int result_alter_activate(...);  // 0xa5546
    static int result_alter_deactivate(...);  // 0xa557d
    static int result_alter_walk_unsupported(...);  // 0xa56a3
    static int result_stop_walking(...);  // 0xa56c2
    static int result_alter_stun(...);  // 0xa570c
    static int result_alter_unstun(...);  // 0xa57ad
    static int object_perform_action(...);  // 0xa92ee
    static int object_queue_op(...);  // 0xaa4bf
    static int object_test_flag(...);  // 0xab186
    static int object_phaser_hit(...);  // 0xab389
    static int object_apply_diffs(...);  // 0xabe0c
    static int object_record_diffs(...);  // 0xabe6a
    static int object_save_counters(...);  // 0xac2ed
    static int object_restore_counters(...);  // 0xac492
    static int diff_record_core(...);  // 0xac773
    static int diff_update_core(...);  // 0xac8ab
    static int diff_apply_core(...);  // 0xacb8c
    static int diff_apply_phaser(...);  // 0xacdde
    static int diff_record_phaser(...);  // 0xaced6
    static int diff_apply_screen(...);  // 0xad042
    static int diff_read_lists(...);  // 0xaf53a
    static int talk_show_line(...);  // 0xafc64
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
class PhaserData {   /* 0x28 bytes */
public:
    unsigned char reserved_00[0x6];
    signed char healthMax;             /**< +0x06 */
    signed char health;                /**< +0x07 */
    unsigned char reserved_08;
    signed char stunThreshold;         /**< +0x09 */
    unsigned char reserved_0a[0x1e];
};

/** @brief Allocator tag: planetR. sizeof = 0x24. Globals: [] */
/* PlanetR (0x24 bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: reactR. sizeof = 0x30. Globals: [] */
/* ReactR (0x30 bytes): see its own header; only pointers to it are used here. */

/** @brief Allocator tag: SCRIPT. sizeof = 0x70. Globals: [] */
class SCRIPT {   /* 0x70 bytes */
public:
    unsigned char reserved_00[0x70];
};

/** @brief Allocator tag: SHIP UNIT. sizeof = 0xf8. Globals: [] */
class SHIPUNIT {   /* 0xf8 bytes */
public:
    unsigned char name;                /**< +0x00 */
    unsigned char reserved_01[0x1f];
    int units;                         /**< +0x20 */
    unsigned int unit_count;           /**< +0x24 */
    Menu *zone_0;                      /**< +0x28 */
    Menu *zone_1;                      /**< +0x2c */
    Menu *zone_2;                      /**< +0x30 */
    Menu *zone_3;                      /**< +0x34 */
    Menu *zone_4;                      /**< +0x38 */
    Menu *zone_5;                      /**< +0x3c */
    Menu *zone_6;                      /**< +0x40 */
    Menu *zone_7;                      /**< +0x44 */
    unsigned char reserved_48[0x4];
    int ship;                          /**< +0x4c */
    unsigned char ship_class;          /**< +0x50 */
    unsigned char reserved_51[0x3];
    unsigned long unused_54;           /**< +0x54 */
    unsigned char power_block;         /**< +0x58 */
    unsigned char reserved_59[0xb];
    unsigned long reactor_a_tick;      /**< +0x64 */
    unsigned long reactor_a_step_tick; /**< +0x68 */
    unsigned char reserved_6c[0x4];
    unsigned char reactor_a_unit;      /**< +0x70 */
    unsigned char reserved_71[0xf];
    unsigned long reactor_b_tick;      /**< +0x80 */
    unsigned long reactor_b_step_tick; /**< +0x84 */
    unsigned char reserved_88[0x4];
    unsigned char reactor_b_unit;      /**< +0x8c */
    unsigned char reserved_8d[0xb];
    unsigned long grid_tick;           /**< +0x98 */
    unsigned char battery_unit;        /**< +0x9c */
    unsigned char reserved_9d[0x23];
    int report[14];                    /**< +0xc0 */
    static int gl_link_unit_gauges(...);  // 0x70220
    static int gl_ship_unlink_gauges(...);  // 0x70430
    static int gl_ship_free(...);  // 0x70a3c
    static int gl_build_zone_lists(...);  // 0x70a96
    static int gl_free_zone_lists(...);  // 0x71750
    static int gl_reset_timers(...);  // 0x71968
    static int gl_init_power_block(...);  // 0x71eb4
    static int ai_hold_current_power(...);  // 0x76240
};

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
    unsigned char reserved_00[0x4];
    unsigned char frame_delay;         /**< +0x04 */
    unsigned char reserved_05[0x3];
    unsigned char next_tick;           /**< +0x08 */
    unsigned char reserved_09[0x3];
    int frame_count;                   /**< +0x0c */
    unsigned char frame;               /**< +0x10 */
    unsigned char reserved_11[0x3];
    unsigned int width;                /**< +0x14 */
    unsigned int height;               /**< +0x18 */
    unsigned char frames;              /**< +0x1c */
    unsigned char reserved_1d[0x5f];
    int *data;                         /**< +0x7c */
    unsigned int *data_end;            /**< +0x80 */
    unsigned char packed;              /**< +0x84 */
    unsigned char reserved_85[0x3];
    static int anim_parse_frames(...);  // 0x78830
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
    static int mono_window_close(...);  // 0x2cac9
    static int mono_window_free(...);  // 0x2cb56
    static int mono_window_draw(...);  // 0x2cbdf
    static int mono_window_to_front(...);  // 0x2cc33
    static int mono_window_minimize(...);  // 0x2cce5
    static int mono_window_restore(...);  // 0x2cd0e
    static int mono_window_draw_framed(...);  // 0x2cd5d
    static int mono_window_visible_rect(...);  // 0x2d289
    static int mono_window_to_back(...);  // 0x2d5c5
    static int mono_window_store_values(...);  // 0x2d61c
    static int mono_window_read_values(...);  // 0x2d752
    static int mono_window_resize(...);  // 0x2d9ab
    static int mono_window_drag(...);  // 0x2daab
    static int mono_dialog_draw(...);  // 0x2e292
    static int mono_field_draw(...);  // 0x2e583
    static int mono_fields_draw(...);  // 0x2e7cf
    static int mono_field_highlight(...);  // 0x2eaac
    static int mono_field_edit(...);  // 0x2eafb
    static int mono_text_window_draw(...);  // 0x2eb41
    static int mono_field_at_pointer(...);  // 0x2ecbb
    static int mono_window_scroll_drag(...);  // 0x2f64c
    static int mono_window_update_scroll(...);  // 0x2f836
    static int mono_window_draw_scrollbars(...);  // 0x2fa69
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
#endif /* STTNG_CLASSES_H */
