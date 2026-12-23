/** @file texture.h
 *  @brief Functions of space/texture.cpp. */
#ifndef TREK_TEXTURE_H
#define TREK_TEXTURE_H
#include "types.h"

struct AnimTexture;
struct Bitmap;
struct CombatShip;
struct Model;
struct Object3D;
struct ShipBillboard;
class T3DANIM;
struct Vec3f;

void texture_angles_to_point(uint *out_angles, Vec3f from, Vec3f to);
AnimTexture *texture_anim_create(T3DANIM *sprt, const char *tag);
void texture_anim_free(AnimTexture *texture);
int texture_anim_step(AnimTexture *anim);
void texture_avoid_collision(CombatShip *ship);
bool texture_bind_animation(Object3D *obj_wrapper, AnimTexture *anim_tex, char *name);
void texture_draw_tactical_grid(CombatShip **ships, int count);
void texture_draw_tactical_track(CombatShip *ship, void *points, unsigned char color);
Material *texture_find_slot(Model *mesh, int name);
void texture_free(Bitmap *texture);
void texture_grid_draw(void);
void texture_grid_erase_ship(CombatShip *ship);
void texture_grid_erase_ships(CombatShip **ships, uint count);
void texture_grid_init(void);
void texture_grid_init_ship(CombatShip *ship,int color,int second_color);
void texture_grid_place_ships(CombatShip **ships, unsigned int count);
void texture_grid_plot_ships(CombatShip **ships, uint count);
void texture_grid_plot_torpedoes(void);
void texture_grid_zoom_in(void);
void texture_grid_zoom_out(void);
int texture_hit_chance(CombatShip *ship);
Bitmap *texture_load_file(char *file);
void texture_move_billboard(ShipBillboard *board);
bool texture_ship_is_cloaked(CombatShip *ship);
uint texture_ship_side_of_point(CombatShip *ship, float *point);
void texture_turn_towards(CombatShip *ship, Vec3f *target, float *angles);

#endif
