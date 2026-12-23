/** @file combat.h  The records of a space battle: the ships, their engineering units, the battle itself and the camera.
 *
 *  Sizes come from the allocations (ENTITY 0x7ec in geoload.cpp, SHIP UNIT 0xf8 and Units n * 0x9c in gl.cpp, combat 0x40, Camera 0x2c);
 *  members from the code that reads and writes them. [asm]  `untouched_after_x` is a gap behind member x that no code reads or writes, `unused_NN` is only set or cleared. */
#ifndef COMBAT_H
#define COMBAT_H
#include "lib3d_types.h"
struct Panel; struct Gauge;
#pragma pack(1)

class Object;
class SCRIPT;
class T3DANIM;
class SHIPUNIT;
struct CombatShip;
struct EngineeringUnit;


#include "vec3f.h"
struct ListNode;
class MajorOrd;

/** An animated texture bound to a material ("ANIMTEXTURE"). */
struct AnimTexture {   /* 0x20 bytes */
    T3DANIM *source;               /**< +0x00 the frames */
    Bitmap **slot;                 /**< +0x04 the material's bitmap pointer it replaces */
    Bitmap *bitmap;                /**< +0x08 the frame shown */
    Bitmap *old_bitmap;            /**< +0x0c what the material had before */
    int frame_tick;                /**< +0x10 when the frame was shown */
    int frame;                     /**< +0x14 */
    void *pixels;                  /**< +0x18 the unpacked frame, 0 when the frames are not packed */
    unsigned char packed;          /**< +0x1c */
    unsigned char _pad1d[3];
};


/** One engineering unit of a ship: a phaser bank, a shield section, a reactor... */
struct EngineeringUnit {   /* 0x9c bytes */
    char name[0x20];
    int type;                      /**< +0x20 UnitType */
    int unused_minus_one_a;             /**< -1 in every row of the unit table [data] */
    int zone;                      /**< +0x28 */
    int index;                     /**< +0x2c number within its type; also its palette slot */
    int power;                     /**< +0x30 the power it holds */
    int power_setting;             /**< +0x34 the power it is told to hold */
    int max_power;                 /**< +0x38 */
    int nominal_draw;              /**< +0x3c */
    int charge_interval;           /**< +0x40 ticks for one point of power up */
    int discharge_interval;        /**< +0x44 and down */
    int drain_tick;                /**< +0x48 */
    int drain_rate;                /**< +0x4c */
    int unused_levels[2];            /**< 20 (10 for the warp core) and 50 in the unit table [data] */
    int next_tick;                 /**< +0x58 when its power changes next */
    int repair_tick;               /**< +0x5c */
    int damage;                    /**< +0x60 */
    int damage_shown;              /**< +0x64 what the damage gauge has reached */
    int unused_saved_value;                 /**< +0x68 only saved and loaded; 1 in the unit table */
    int minimum_damage;            /**< +0x6c */
    int damage_capacity;           /**< +0x70 */
    int unused_minus_one_b;             /**< -1 in the unit table [data] */
    int stability;                 /**< +0x78 */
    int unused_limits[2];            /**< in the unit table the second is 60% of the first [data] */
    int weight;                    /**< +0x84 its share of the ship's condition and of the damage a hit does */
    Gauge *power_gauge;      /**< +0x88 */
    Gauge *damage_gauge;     /**< +0x8c */
    int power_limit;               /**< +0x90 */
    int repair_target;             /**< +0x94 */
    int requested_power;           /**< +0x98 */
};
RECORD_FIELDS(EngineeringUnit, "b32 i26 p2 i3")

/** One reactor's timing in a ship's power block. */
struct ReactorState {   /* 0x1c bytes */
    int unused_mask;                 /**< +0x00 set to 0xffff, never read */
    int delta;                     /**< +0x04 change of output per step */
    int step_interval;                 /**< +0x08 set to one second, never read */
    int tick;                      /**< +0x0c */
    int step_tick;                 /**< +0x10 */
    int override_level;            /**< +0x14 */
    EngineeringUnit *unit;         /**< +0x18 */
};
/** How a ship makes and stores its power. */
struct ShipPower {   /* 0x68 bytes */
    ReactorState reactors[2];      /**< +0x00 */
    int reserve;                   /**< +0x38 power not given to any unit */
    int grid_interval;                 /**< +0x3c set to one second, never read */
    int grid_tick;                 /**< +0x40 */
    EngineeringUnit *battery_unit; /**< +0x44 */
    int torpedoes;                 /**< +0x48 */
    int unused_counts[2];              /**< +0x4c set to 0 and 2, never read */
    int untouched_after_counts[3];   /**< +0x54 */
    int used;                      /**< +0x60 what the units draw */
    int surplus;                   /**< +0x64 what is left of the reactors' output */
};
RECORD_FIELDS(ShipPower, "i6 p i6 p i3 p i8")

/** A ship's engineering systems ("SHIP UNIT"). */
/** What the last status check of a ship found, and which events were reported. */
struct ShipReport {   /* 0x38 bytes */
    int state;                     /**< +0x00 1 its beam hit, 2 it was hit [inf] */
    int unused_zero;   /**< +0x04 */
    unsigned reported;             /**< +0x08 one bit per event whose script ran */
    int unused_marker_value, marker_exit_cursor, marker_exit_flags, unused_value;
    int damage, damage_capacity;   /**< +0x1c sums over the units */
    int power, maximum_power;      /**< +0x24 */
    int damage_percent, power_percent;   /**< +0x2c */
    int health;                    /**< +0x34 */
};
RECORD_FIELDS(ShipReport, "i14")
class SHIPUNIT {   /* 0xf8 bytes */
public:
    char name[0x20];
    EngineeringUnit *units;        /**< +0x20 */
    unsigned int unit_count;       /**< +0x24 35 for the Enterprise, 20 for the others */
    ListNode *zones[8];            /**< +0x28 its units by zone */
    int untouched_after_zones;   /**< +0x48 */
    CombatShip *ship;              /**< +0x4c */
    int ship_class;                /**< +0x50 */
    int alarm_tick;                /**< +0x54 */
    ShipPower power;          /**< +0x58 */
    ShipReport report;             /**< +0xc0 */
    void link_gauges();   /**< DOS 0x70220:  */
    void unlink_gauges();   /**< DOS 0x70430: Detaches the gauges from the ship's units and frees its zone lists. */
    void free_systems();   /**< DOS 0x70a3c: Frees a ship's units and the ship's engineering record. */
    void build_zone_lists();   /**< DOS 0x70a96: Makes the eight lists of units that belong with this one [inf]; ships of kind 2 (or... */
    void free_zone_lists();   /**< DOS 0x71750: Frees the eight zone lists of a ship. */
    void hold_current_power();   /**< DOS 0x76240: Makes each unit's present power its commanded level. */
    void update_condition();   /**< DOS 0x75adc: Works out a ship's condition; an enemy that cannot flee starts its self-destruct when... */
    int enemy_condition();   /**< DOS 0x75c38: Returns the condition of an enemy ship in percent. */
    int status_report(char update_display);   /**< DOS 0x75d5e:  */
    void apply_beam_hit(int shield_number, int hit_power);   /**< DOS 0x6d830: Absorbs a hit with the selected shield and distributes any damage that gets through. */
    void apply_torpedo_hit(int shield_num, int unused_arg);   /**< DOS 0x6def7: Apply a photon torpedo hit to a ship shield, handling repulsion, penetration, and... */
    void roll_system_failures(int check_fps);   /**< DOS 0x6e650: Roll for catastrophic system failures (shields, phasers, all systems, reactors, or... */
    int ship_condition();   /**< DOS 0x6f5b9:  */
    int shield_power_percent();   /**< DOS 0x6f8d1: Returns the power of the first six units (the shields) as a percentage of their maximum. */
    int reactor_power_percent();   /**< DOS 0x6f99f: Returns the power of units 17-19 (battery, fusion and antimatter reactor of an... */
    int other_weapons_percent();   /**< DOS 0x6fa2b:  */
    int other_engines_percent();   /**< DOS 0x6facf:  */
    void scale_power(int unit_type, int percent);   /**< DOS 0x708ba:  */
    void set_unit_power(int type,int nominal,int maximum,int power);   /**< DOS 0x7095c: Sets power, maximum and nominal power of all units of a type (0x100e: every type). */
    void set_unit_damage(int type,int limit_low,int limit_high,int damage);   /**< DOS 0x709cc: Sets damage and its limits for all units of a type (0x100e: every type). */
    void gauge_drag(Panel *panel, Gauge *gauge);   /**< DOS 0x72440:  */
    void update_power();   /**< DOS 0x727c6:  */
    void reactor_tick();   /**< DOS 0x72df2:  */
    void unit_damage_tick(EngineeringUnit *unit);   /**< DOS 0x73452:  */
    void unit_power_tick(EngineeringUnit *unit);   /**< DOS 0x7382e:  */
    void unit_power_step(EngineeringUnit *unit);   /**< DOS 0x73afc:  */
    void update_reactor(EngineeringUnit *unit);   /**< DOS 0x73f02: Moves a reactor unit's power one step towards its target and updates its gauge. */
    void command_power_by_type(int key, int amount);   /**< DOS 0x74194: Moves a reactor unit's power one step towards its target and updates its gauge. */
    void set_target_by_type(int key, int amount);   /**< DOS 0x74283: Sets the target power of all units of a type to a percentage of their maximum. */
    int fire_phaser_banks(float fraction,int distance,char drain);   /**< DOS 0x74aa0: Fires up to two phaser banks on a ship, optionally draining bank energy, and returns... */
    int weakest_shield();   /**< DOS 0x78046: Finds the weakest shield index on a ship (8 shields for player, 2 for enemy). */
    int strongest_shield();   /**< DOS 0x7821d: Finds the strongest shield index on a ship (8 shields for player, 2 for enemy). */
};

/** A place and heading a ship has passed through. */
struct ShipPose {   /* 0x18 bytes */
    float position[3];
    int angles[3];
};

/** A ship's rudder and throttle. */
struct ShipSteering {   /* 0x18 bytes */
    unsigned int flags;
    float axis[3];                 /**< +0x04 yaw, pitch, roll */
    float throttle;                /**< +0x10 */
    unsigned int decay_mode;       /**< +0x14 */
};

/** What moves a ship, from CombatShip::position on; the flight code works on this part alone. */
struct ShipMotion {   /* 0x8c bytes */
    float position[3];
    float velocity[3];             /**< +0x0c */
    int angle_deltas[3];           /**< +0x18 the turn of this frame */
    int angles[3];                 /**< +0x24 yaw, pitch, roll */
    ShipSteering steering;         /**< +0x30 */
    int untouched_after_steering[6];   /**< +0x48 */
    int unused_zero;
    float desired_speed;           /**< +0x64 */
    float speed;                   /**< +0x68 */
    int unused_zeros[4];
    float max_speed;               /**< +0x7c */
    float default_speed;           /**< +0x80 */
    int untouched_after_default_speed;   /**< +0x84 */
    int last_update_tick;          /**< +0x88 */
};

/** A phaser beam of a ship. */
struct ShipBeam {   /* 0x3c bytes */
    Object3D *object;              /**< +0x00 */
    Gauge *drain;            /**< +0x04 the gauge it drains, player's ship only */
    AnimTexture *effect;           /**< +0x08 */
    EngineeringUnit *unit;         /**< +0x0c the phaser bank that fires it */
    float origin[3];               /**< +0x10 */
    unsigned char timed;           /**< +0x1c it stops at end_time */
    unsigned char _pad1d[3];
    float miss_offset[3];          /**< +0x20 how far beside the target a miss passes */
    int restore;                   /**< +0x2c the gauge's value to put back when it ends */
    int end_time;                  /**< +0x30 */
    int start_time;                /**< +0x34 */
    int active;                    /**< +0x38 */
};

/** A textured panel that always faces the camera (explosion, shield bubble). */
struct ShipBillboard {
    unsigned char untouched_at_start;   /**< +0x00 */
    unsigned char visible;         /**< +0x01 */
    unsigned char _pad02[2];
    float position[3];             /**< +0x04 */
    float velocity[3];             /**< +0x10 */
    Vec3f *hit_position;    /**< +0x1c where the hit on a shield came from */
    int untouched_after_hit_position[2];   /**< +0x20 */
    int appear_tick;               /**< +0x28 */
    T3DANIM *source;               /**< +0x2c the frames */
    AnimTexture *animation;        /**< +0x30 */
    Object3D placed;               /**< +0x34 */
    Object3D *object;              /**< +0xb0 its `placed` */
};

/** Bits of CombatShip::flags.  geoload_classify_combat_model gives a ship the SHIP_HAS_* and SHIP_FRIENDLY bits by its class; the rest
 *  is state. */
enum ShipFlag {
    SHIP_ATTACKED = 1,             /**< somebody has fired on it (the tactics test "when fired upon") */
    SHIP_UNDER_FIRE = 2,
    SHIP_ATTACKING = 4,            /**< it has fired */
    SHIP_FLAG_8 = 8,               /**< set when an explosion or a shield bubble starts, never tested */
    SHIP_FLAG_10 = 0x10,           /**< set when an explosion starts, never tested */
    SHIP_BLOWN_UP = 0x80,          /**< its destruction has started */
    SHIP_HAS_PHASERS = 0x200, SHIP_HAS_TORPEDOES = 0x400,
    SHIP_HAS_DAMAGE_PICTURES = 0x800,
    SHIP_HAS_DEBRIS_MODELS = 0x1000, /**< debris of its own, not the generic one */
    SHIP_HAS_CLOAK = 0x2000,
    SHIP_HAS_TACTICS = 0x4000,     /**< its tactics are in <class>.bin unless named */
    SHIP_HAS_FAR_MODEL = 0x8000,   /**< a simpler model (.3dr, .mtr) for the distance */
    SHIP_BLAST_HURTS = 0x80000,    /**< its explosion damages its target (self-destruct) */
    SHIP_DISABLED = 0x100000,      /**< no reactor power or no engines left */
    SHIP_NO_SHIELDS = 0x200000,
    SHIP_NO_WEAPONS = 0x400000,    /**< status_report: no weapons; enemy_condition stores its "engines" percentage here */
    SHIP_SENSORS_DEAD = 0x800000,  /**< the player's: no sensor power at all */
    SHIP_SENSORS_WEAK = 0x1000000, /**< the player's: sensor power below 40% */
    SHIP_CLOAKED = 0x2000000,
    SHIP_SHIELDS_DELEGATED = 0x4000000, /**< the player's: shields were raised once with engineering delegated */
    SHIP_FRIENDLY = 0x8000000,     /**< not hostile until it fires */
    SHIP_MORPHING = 0x10000000     /**< the mother ship opens or closes its hull; it cannot launch torpedoes until open */
};

/** CombatShip::cloak_level of a ship that is wholly cloaked. */
#define CLOAK_FULL 0x4000

/** Two of the ship flags that ai.cpp sets as bit fields. */
struct ShipFlagBits {
    unsigned int low : 21;
    unsigned int no_shields : 1;
    unsigned int no_engines : 1;
    unsigned int high : 9;
    ShipFlagBits &shields_down(int down) { no_shields = down; return *this; }
    ShipFlagBits &engines_down(int down) { no_engines = down; return *this; }
};

/** A ship in a battle ("ENTITY"). */
struct CombatShip {   /* 0x7ec bytes */
    char name[0x14];               /**< +0x000 */
    char *talk;                    /**< +0x014 */
    signed char ship_class;        /**< +0x018 ShipClass */
    unsigned char _pad019[3];
    int slot;                      /**< +0x01c its number in Combat::ships */
    SHIPUNIT *units;               /**< +0x020 */
    int destroyed;                 /**< +0x024 */
    union {
        unsigned int flags;        /**< +0x028 ShipFlag */
        ShipFlagBits flag_bits;
    };
    float radius;                  /**< +0x02c */
    float dimensions[3];           /**< +0x030 */
    int alert_level;               /**< +0x03c */
    int max_strength;              /**< +0x040 */
    int strength;                  /**< +0x044 */
    Object3D placed_model;         /**< +0x048 */
    Object3D *model;               /**< +0x0c4 its placed_model */
    unsigned int view_flags;       /**< +0x0c8 */
    Object *object;                /**< +0x0cc the story object, 0 if none */
    MajorOrd *scripts[16];         /**< +0x0d0 the story entries of the ship object by event (0 = hailed [inf], 11 = destroyed) */
    int cloak_level;               /**< +0x110 0x4000 = fully cloaked */
    int cloak_step;                /**< +0x114 */
    int material_count;            /**< +0x118 */
    Damage *damage_effects;        /**< +0x11c */
    AudioSample *phaser_sound;          /**< +0x120 */
    AudioSample *torpedo_sound;         /**< +0x124 */
    int untouched_after_torpedo_sound;   /**< +0x128 */
    ShipMotion motion;             /**< +0x12c where it is and how it moves */
    float waypoint[3];             /**< +0x1b8 */
    unsigned char has_waypoint;    /**< +0x1c4 */
    unsigned char _pad1c5[3];
    ShipPose trail[31];            /**< +0x1c8 the newest first */
    int untouched_after_trail[6];   /**< +0x4b0 */
    float steering_samples[32];    /**< +0x4c8 */
    CombatShip *target;            /**< +0x548 */
    int think_count;               /**< +0x54c */
    SCRIPT *tactics;               /**< +0x550 */
    unsigned char autopilot;       /**< +0x554 */
    unsigned char _pad555[3];
    Object3D *torpedo_object;      /**< +0x558 */
    T3DANIM *torpedo_frames;       /**< +0x55c */
    AnimTexture *torpedo_animation;    /**< +0x560 */
    SHIPUNIT *systems;             /**< +0x564 */
    int untouched_after_systems;   /**< +0x568 */
    float weapon_mounts[3][3];     /**< +0x56c where the beams leave the hull */
    unsigned int beam_count;       /**< +0x590 */
    int beams_firing;              /**< +0x594 */
    T3DANIM *beam_frames;          /**< +0x598 */
    ShipBeam beams[6];             /**< +0x59c */
    ShipBillboard *explosion;      /**< +0x704 */
    unsigned char exploding;       /**< +0x708 */
    unsigned char _pad709[3];
    ShipBillboard *shield_bubble;  /**< +0x70c */
    unsigned char shield_shown;    /**< +0x710 */
    unsigned char marker_drawn;    /**< +0x711 it is on the tactical grid */
    unsigned char _pad712[2];
    int marker_color;              /**< +0x714 */
    int marker_color_2;            /**< +0x718 */
    int marker_x;                  /**< +0x71c */
    int marker_y;                  /**< +0x720 */
    int marker_ground_x;
    int marker_ground_y;           /**< +0x728 */
    Vec3f marker_trail[5];         /**< +0x72c */
    int marker_points[15];         /**< +0x768 */
    unsigned char marker_visible;  /**< +0x7a4 */
    unsigned char _pad7a5[3];
    int explode_tick;              /**< +0x7a8 */
    int untouched_after_explode_tick;   /**< +0x7ac */
    int next_trail_tick;           /**< +0x7b0 */
    int assessment_tick;           /**< +0x7b4 */
    int advice_tick;               /**< +0x7b8 */
    int tactics_resume_tick;       /**< +0x7bc */
    int countdown_tick;            /**< +0x7c0 */
    int cutscene_tick;             /**< +0x7c4 */
    int untouched_after_cutscene_tick;   /**< +0x7c8 */
    int tactics_tick;              /**< +0x7cc */
    int combat_update_tick;        /**< +0x7d0 */
    int cripple_tick;              /**< +0x7d4 */
    int untouched_after_cripple_tick[3];   /**< +0x7d8 */
    int morph_step;                /**< +0x7e4 0 to 6 */
    int morph_tick;                /**< +0x7e8 */
};

/** Active flight record shared by the torpedo pool. */
struct TorpedoFlight {
  char lock_on;
  char active;
  char untouched_after_active[6];   /**< +0x02 */
  int speed;                      /**< distance a second */
  unsigned int frame_index;
  unsigned int frame_count;
  int flight_range;
  unsigned int launch_tick;
  unsigned int impact_tick;
  unsigned int expiry_tick;
  float position[3];
  char untouched_after_position[12];   /**< +0x30 */
  unsigned int yaw;
  unsigned int pitch;
  unsigned int roll;
  AnimTexture *animation;
  CombatShip *firing_ship;
  CombatShip *target_ship;
  Object3D *weapon_model;
};

/** The battle (g_combat_state). */
class Combat {   /* 0x40 bytes */
public:
    unsigned int ship_count;       /**< +0x00 */
    CombatShip *target;            /**< +0x04 the ship on the scanner */
    int ship_slot;                 /**< +0x08 */
    CombatShip *player;            /**< +0x0c also ships[0] */
    CombatShip *ships[8];          /**< +0x10 */
    Object *enter_marker;          /**< +0x30 screen object with load flag 0x40000 */
    Object *exit_marker;           /**< +0x34 load flag 0x10000; becomes the team lead */
    Object *warp_marker;           /**< +0x38 load flag 0x20000 */
    int unused_marker;
};


/** Moves the camera for one frame. */
typedef int CameraUpdate(void);

/** One request for the camera. */
struct CameraShot {   /* 0x18 bytes */
    CameraUpdate *update;
    CombatShip *ship;              /**< +0x04 */
    unsigned int mode;             /**< +0x08 */
    int priority;                  /**< +0x0c */
    int expires;                   /**< +0x10 */
    int started;                   /**< +0x14 */
};

/** The space camera (g_camera). */
class Camera {   /* 0x2c bytes */
public:
    int mode;             /**< +0x00 CameraMode of the shot on screen */
    int angle_x;          /**< +0x04 */
    int angle_y;          /**< +0x08 */
    int angle_z;          /**< +0x0c */
    int orbit_angles[3];           /**< +0x10 */
    float position_x;              /**< +0x1c */
    float position_y;              /**< +0x20 */
    float position_z;              /**< +0x24 */
    CameraShot *current_shot;      /**< +0x28 */
};
#pragma pack()
/** The functions that take a null ship for the player's use this; that is also why they are not methods. */
#define DEFAULT_SHIP(ship) \
  if (ship == 0) { \
    ship = g_player_systems; \
  }

#endif
