/** @file gl.h
 *  @brief Functions of engineer/gl.cpp. */
#ifndef TREK_GL_H
#define TREK_GL_H
#include "types.h"

struct CombatShip;
struct EngineeringUnit;
struct Panel;
class SHIPUNIT;
struct ShipPower;

void gl_debug_stub_c(void);
void gl_diagram_slot_store(int *slot,EngineeringUnit *unit);
void gl_draw_changed_gauges(Panel *page);
void gl_draw_power_columns(ShipPower *self);
void gl_init_power_block(SHIPUNIT *self,ShipPower *power);
void gl_palette_flush(void);
void gl_palette_queue(int first, int count, char *rgb);
void gl_palette_queue_init(void);
void gl_palette_rotate(int from, int to);
void gl_panel_light(int light, int on);
void gl_reset_all_damage(void);
void gl_reset_timers(SHIPUNIT *self);
SHIPUNIT *gl_ship_create(CombatShip *ship);
void gl_update_diagram_colors(Panel *page);
int ship_engines_percent(SHIPUNIT *ship);
int ship_power_percent(SHIPUNIT *ship);
int ship_sensors_percent(SHIPUNIT *ship);
int ship_shield_percent(SHIPUNIT *ship);
int ship_total_power_percent(SHIPUNIT *ship);
int ship_weapons_percent(SHIPUNIT *ship);

#endif
