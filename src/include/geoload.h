/** @file geoload.h
 *  @brief Functions of space/geoload.cpp. */
#ifndef TREK_GEOLOAD_H
#define TREK_GEOLOAD_H
#include "types.h"

/** CombatShip::ship_class, by the model's file name (geoload_classify_combat_model). */
enum ShipClass {
    SHIP_CHODAK = 0, SHIP_ROMULAN = 1, SHIP_ENTERPRISE = 2, SHIP_KLINGON = 3, SHIP_PROBE = 4, SHIP_FERENGI = 5,
    SHIP_STARBASE = 6, SHIP_GARIDIAN = 7, SHIP_SHUTTLE = 8, SHIP_MOTHER = 9, SHIP_BX = 10   /* models "bx" */
};

struct Vec3f;
struct CombatShip;
struct ListNode;
class Object;
struct ShipBillboard;

ShipBillboard *geoload_create_billboard(char *name);
int geoload_classify_combat_model(char *resource_name,uint *object_flags);
void geoload_create_combat(void);
CombatShip *geoload_create_combat_ship(int ship_type, uint load_flags, char *tactics_filename, int shield_variant);
CombatShip *geoload_cycle_target(int direction);
void geoload_free_billboard(ShipBillboard *billboard,int keep_geometry);
void geoload_free_combat(void);
void geoload_free_ship_animation(CombatShip *ship);
void geoload_load_combat_screen(int room_id);
void geoload_load_shield_animation(CombatShip *ship,char *file_name);
void geoload_place_ship(CombatShip *ship,Vec3f *position);
void geoload_print_settings(void);
void geoload_remove_ship(CombatShip *ship);
CombatShip *geoload_select_target(int slot);
void geoload_set_battle_scripts(CombatShip *ship,ListNode *scripts);
void geoload_set_ship_angles(CombatShip *ship,int angle_x,int angle_y,int angle_z);
const char *geoload_tactics_file(Object *self);
bool geoload_type_has_several(int type);
void geoload_update_ship(CombatShip *ship);
void geoload_update_ship_map_cells(void);

#endif
