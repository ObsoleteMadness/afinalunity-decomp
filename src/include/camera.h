/** @file camera.h
 *  @brief Functions of space/camera.cpp. */
#ifndef TREK_CAMERA_H
#define TREK_CAMERA_H
#include "types.h"

/** What the space camera does with its ship: the index into g_camera_update_funcs (DOS 0x167e98) [data]. */
enum CameraMode {
    CAMERA_FRONT = 0,   /**< ahead of the ship, looking back */
    CAMERA_PORT = 1,
    CAMERA_STARBOARD = 2,
    CAMERA_TOP = 3,
    CAMERA_BOTTOM = 4,
    CAMERA_BEHIND_TURRET = 5,
    CAMERA_TORPEDO = 6,
    CAMERA_ALL_SHIPS = 7,
    CAMERA_FLY_IN = 8,
    CAMERA_ROLL_ORBIT = 9,
    CAMERA_YAW_ORBIT = 10,
    CAMERA_HOLD = 11,
    CAMERA_OVER_SHOULDER = 12,
    CAMERA_STATIC_FIRST = 13,
    CAMERA_USER_ORBIT = 14,
    CAMERA_STATIC_SECOND = 15,
    CAMERA_AIM_AT_TARGET = 16,   /**< camera_aim_at_target: stays and turns to the ship */
    CAMERA_TURRET = 17,   /**< starts behind the turret, then CAMERA_AIM_AT_TARGET */
    CAMERA_REAR_CHASE = 18
};

/** What happened to a ship that the camera may want to show: the index into g_camera_mode_params (DOS 0x167da4), which gives the CameraMode. */
enum CameraEvent { CAMERA_ON_SHIP_FIRES = 0, CAMERA_ON_SHIP_DESTROYED = 2, CAMERA_ON_SHIP_HIT = 3, CAMERA_ON_SHIP_STEERS = 4, CAMERA_ON_SHIP_CLOAKS = 5 };

/** How much a ship matters to the camera: CombatShip::view_flags. */
enum CameraShip { CAMERA_SHIP_OTHER = 1, CAMERA_SHIP_TARGET = 2, CAMERA_SHIP_PLAYER = 4 };

/** How much such a shot matters; CombatShip::view_flags gives the low bits. */
enum CameraRank {
    CAMERA_RANK_STEERS = 0x2000, CAMERA_RANK_FIRES = 0x4000, CAMERA_RANK_HIT = 0x8000, CAMERA_RANK_CLOAKS = 0x10000, CAMERA_RANK_DESTROYED = 0x40000,
    CAMERA_RANK_CHOSEN = 0xffffff  /**< asked for by the player or the script: nothing beats it */
};

struct SystemGauge;
struct Vec3f;
struct CombatShip;
struct EngineeringUnit;

void camera_aim_at_target(void);
void camera_auto_cycle(void);
void camera_bind_scanner_ship(CombatShip *ship);
void camera_clear_scanner_ships(void);
void camera_create(void);
void camera_cut_to(CombatShip *ship, int mode);
void camera_frame_all_ships(void);
void camera_free(void);
bool camera_mode_all_ships(void);
bool camera_mode_bottom(void);
char camera_mode_fly_in(void);
bool camera_mode_front(void);
bool camera_mode_hold(void);
bool camera_mode_over_shoulder(void);
bool camera_mode_port(void);
bool camera_mode_rear_chase(void);
char camera_mode_roll_orbit(void);
bool camera_mode_starboard(void);
bool camera_mode_static_first(void);
bool camera_mode_static_second(void);
bool camera_mode_top(void);
bool camera_mode_torpedo(void);
bool camera_mode_turret(void);
bool camera_mode_user_orbit(void);
char camera_mode_yaw_orbit(void);
void camera_own_system_gauges(EngineeringUnit *ship,SystemGauge *gauges);
void camera_pick_from_stack(void);
bool camera_place_behind_turret(void);
void camera_place_horizontal(CombatShip *ship, uint angle, float dist);
void camera_place_vertical(CombatShip *ship, uint angle, float dist, char flip_up);
void camera_push_out_of_ship(void);
void camera_remove_ship(CombatShip *ship);
void camera_request(CombatShip *ship, int mode, int priority);
void camera_reset_view(void);
CombatShip *camera_ship_in_range(void);
void camera_stack_clear(void);
void camera_step_orbit(int delta_angle);
void camera_target_system_gauges(EngineeringUnit *ship,SystemGauge *gauges);
void camera_try_warp_out(CombatShip *ship);
void camera_unit_group_gauge(EngineeringUnit *units, int *ids, SystemGauge *out);
void camera_update(void);
bool camera_within_distance(Vec3f *pos_a, Vec3f *pos_b, float max_dist);

#endif
