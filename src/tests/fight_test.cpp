/** @file fight_test.cpp
 *  @brief Fights whole battles without the story, picture by picture. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "fight_test.h"
#include "minmax.h"
#include "codes.h"
#include "colors.h"
#include "geoload.h"
#include "clock.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "ai.h"
#include "audio.h"
#include "camera.h"
#include "crt.h"
#include "damage.h"
#include "diff.h"
#include "fx.h"
#include "scanner.h"
#include "shiploop.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "string_casts.h"
#include "cues.h"
#include "space_env.h"
#include "engineering_env.h"
#include "gl.h"
#include "flight.h"
#include "flight_controls.h"
#include "lib3d_api.h"
#include "math3d.h"
#include "texture.h"
#include "weapons.h"

int crt_rand(void);                 /* the generator that the game uses */
void crt_srand(unsigned seed);
extern SHIPUNIT *g_player_systems;
#include "screen.h"
#include "object_codes.h"
#include "object.h"
#include "space.h"
#include "tactics.h"
#include "menu.h"
#include "anim.h"

extern char g_sound_enabled;
extern int g_viewscr_trigger_arg;
extern ListNode *g_geoload_sprites;

extern char g_tactic_unlocked;
extern char g_tactic_locked;
extern char g_fight_state_held;
extern int g_torpedo_spread;
extern byte g_weapons_armed;
extern byte g_shields_raised;
extern byte g_shields_raised_full;
extern int g_frame_ticks;
extern float g_frame_seconds;
extern int g_torpedo_count;
extern TorpedoFlight *g_torpedoes;
extern int g_countdown_deadline;
extern int g_scanner_flags;
extern PanelSensor *g_player_sensor_view, *g_target_sensor_view;
extern char g_scanner_line_cur[11 * 3];

/** As scanner.cpp has it. */
struct ScannerMessages {
    char text[15][51];
    char pad[3];
    int scroll_tick, next, first;
};
extern ScannerMessages *g_scanner_msg_queue;

/** As texture.cpp has it. */
struct TacticalGridView {
    int size, detail;
    float scale_x, scale_depth, scale_height, scale_height2, zoom;
    int icon_size;
};
extern TacticalGridView g_grid_view;
extern float g_camera_zoom, g_grid_offset_x, g_grid_offset_y, g_grid_offset_depth;
extern int g_grid_static_deadline, g_tex_power_percent, g_grid_ships_flash_deadline, g_grid_dots[100];
extern byte g_grid_static_on, g_grid_ships_flash_on;
extern Camera g_camera_saved;
extern void *g_frame_buffer;
void stars_update(void);
void texture_grid_draw(void);
void texture_grid_zoom_in(void);
void texture_grid_zoom_out(void);
extern ListNode *g_ship_explosions;
extern int g_alert_level;
void spcutil_combat_step(void);
extern "C" unsigned g_camera_angle_x, g_camera_angle_y, g_camera_angle_z;
extern CameraShot *g_camera_shots;
extern int g_camera_priorities[8], g_camera_cooldowns[8];
extern int g_camera_time_accum, g_camera_held_ship, g_camera_hold_deadline;

/** As fx.cpp has it. */
struct ShipExplosion {
    Object3D parts[6];
    ShipBillboard *billboards[6];
    Vec3f positions[6];
};

namespace {
/** The bits of a number: every version must round alike. */
void exact(Digest &digest, float value) {
    int bits;
    if (value == 0) value = 0;   /* no negative zero */
    memcpy(&bits, &value, sizeof bits);
    digest.number(bits);
}
void exact(Digest &digest, const Vec3f &v) { exact(digest, v.x); exact(digest, v.y); exact(digest, v.z); }

const int STEPS = 1000, CLOCK_STEP = 100000, LAMPS = 8, SPREAD = 230, SHOTS = 50, SHOT_MODES = 19;

/** A battle, and which of its objects are there at the start. */
struct Field {
    int screen;
    std::vector<int> objects;
    std::vector<int> active;
};

/** The objects as at the start, without the story's scripts. */
void prepare(const Field &field) {
    for (size_t i = 0; i < field.objects.size(); i++) {
        Object *object = object_find(field.objects[i]);
        if (!object) continue;
        if (field.active[i]) object->flags.packed |= OBJ_ACTIVE;
        else object->flags.packed &= ~OBJ_ACTIVE;
        if (stricmp(object->name, "enter") == 0) object->entries[ENT_USE] = 0;
        object->entries[ENT_LOOK] = 0;
        if (object->phaser) object->phaser->entries[0] = object->phaser->entries[2] = 0;
    }
}

std::vector<Field> all_fields() {
    std::vector<Field> fields;
    ListNode *list = screen_load_world_tables(WORLD_COMBAT);
    for (ListNode *node = list; node != 0; node = node->next) {
        const WorldScreen *screen = (WorldScreen *)node->data;
        Field field;
        bool found = false;
        field.screen = screen->screen;
        for (int i = 0; i < screen->count; i++) {
            Object *object = object_find(screen->objects[i]);
            const int active = object && (object->flags.packed & OBJ_ACTIVE) ? 1 : 0;
            field.objects.push_back(screen->objects[i]);
            field.active.push_back(active);
            if (active && stricmp(object->name, "enterprise") == 0) found = true;
        }
        if (found) fields.push_back(field);
    }
    lists_free(list, (ListRelease)mem_free);
    std::sort(fields.begin(), fields.end(), [](const Field &a, const Field &b) { return a.screen < b.screen; });
    return fields;
}

/** camera_cut_to, whose table lacks the last two of its functions outside DOS. */
void cut_to(CombatShip *ship, int mode) {
    if (ship == 0 || ship->destroyed) return;
    camera_cut_to(ship, mode < CAMERA_AIM_AT_TARGET ? mode : CAMERA_FRONT);
    g_camera_shots->mode = mode;
    if (mode == CAMERA_AIM_AT_TARGET) g_camera_shots->update = (CameraUpdate *)camera_aim_at_target;
    if (mode == CAMERA_TURRET) g_camera_shots->update = (CameraUpdate *)camera_mode_turret;
    if (mode == CAMERA_REAR_CHASE) g_camera_shots->update = (CameraUpdate *)camera_mode_rear_chase;
}

/** The camera as when the game starts, on the player's ship. */
void prepare_camera() {
    memset(g_camera_shots, 0, SHOTS * sizeof *g_camera_shots);
    memset(g_camera_priorities, 0, sizeof g_camera_priorities);
    memset(g_camera_cooldowns, 0, sizeof g_camera_cooldowns);
    g_camera_time_accum = g_camera_held_ship = g_camera_hold_deadline = 0;
    g_camera_zoom = 3;
    memset(&g_camera_saved, 0, sizeof g_camera_saved);
    camera_reset_view();
    cut_to(g_combat_state->player, CAMERA_FRONT);
}

/** The grid as when the game starts. */
void prepare_grid() {
    const TacticalGridView usual = {40000, 8, 208.34f, 208.34f, 526.32f, 833.32f, 1.0f, 2};
    g_grid_view = usual;
    g_grid_offset_x = g_grid_offset_y = g_grid_offset_depth = 0;
    g_grid_static_deadline = g_grid_ships_flash_deadline = 0;
    g_tex_power_percent = 100;
    g_grid_static_on = g_grid_ships_flash_on = 1;
}

/** An empty screen, so that nothing is left to erase: the original wipes old marks out with holes in the lines. */
void clear_screen() {
    byte *pixels = (byte *)g_frame_buffer;
    memset(pixels, COLOR_GREY_2, 640 * 480);
    for (int row = 0x17; row <= 0x122; row++) memset(pixels + row * 640 + 0x13f, 0, 640 - 0x13f);
    memset(g_grid_dots, 0, sizeof g_grid_dots);
    for (unsigned i = 0; i < g_combat_state->ship_count; i++)
        memset(g_combat_state->ships[i]->marker_points, 0, sizeof g_combat_state->ships[i]->marker_points);
}

/** The checksum of the stars and the tactical grid on the screen. */
int screen_sum() {
    const byte *pixels = (const byte *)g_frame_buffer;
    unsigned sum = 1;
    for (int at = 0x17 * 640; at < 0x123 * 640; at++) sum = sum * 31 + pixels[at];
    return sum & 0xffffff;
}

/** What the player does when the crew do not fight. */
void command(int step) {
    camera_step_orbit((step / 100 % 3 - 1) * 64);
    if (step % 170 == 0) step / 170 % 4 < 2 ? texture_grid_zoom_in() : texture_grid_zoom_out();
    if (g_space_env->delegate_on) return;
    CombatShip *ship = g_combat_state->player;
    if (step % 50 == 0) cut_to(step % 150 == 0 ? g_combat_state->target : ship, step / 50 % SHOT_MODES);
    ship->motion.steering.axis.yaw = (float)(step / 40 * 37 % 201 - 100);
    ship->motion.steering.axis.pitch = (float)(step / 60 * 53 % 201 - 100);
    ship->motion.steering.axis.roll = (float)(step / 90 * 71 % 201 - 100);
    ship->motion.steering.throttle = (float)(step / 200 % 3 * 50);
    g_torpedo_spread = step / 500 % 10 * SPREAD;
    if (step % 90 == 0) weapons_fire_phasers(ship);
    if (step % 130 == 0) weapons_fire_torpedo(ship, 0, 0);
    if (step % 700 == 0) geoload_cycle_target(1);
    if (step % 900 == 0 && g_combat_state->target) fx_cloak_begin(g_combat_state->target);
}

/** What the loop of the tactical screen does after the ships; without the drawing. */
void finish_picture() {
    weapons_torpedo_gauges_update(0);
    weapons_phaser_gauges_update(1);
    if (g_combat_state->target == 0) {
        for (int i = 0; i < LAMPS; i++) g_space_env->animations[i].frame = PANEL_FRAME_OFF;
    } else if (g_combat_state->target->destroyed == 0) {
        scanner_show_target_side();
    }
    /* The original leaves a beam active, without a picture, when its ship or its target cloaks, and counts it off again in every
       picture. That is kept; the beam only gets a picture that stays at the first frame, which does the same as none, because
       weapons_fire_beams reads through the null pointer when another bank fires. */
    for (unsigned i = 0; i < g_combat_state->ship_count; i++) {
        CombatShip &ship = *g_combat_state->ships[i];
        for (unsigned k = 0; k < ship.beam_count; k++) {
            ShipBeam &beam = ship.beams[k];
            if (beam.active == 0 || beam.effect != 0) continue;
            beam.effect = texture_anim_create(ship.beam_frames, "p->txtr");
            beam.effect->frame_tick = g_game_clock + 1000000;
        }
    }
}

void look(Digest &digest) {
    for (unsigned i = 0; i < g_combat_state->ship_count; i++) {
        CombatShip &ship = *g_combat_state->ships[i];
        int beams = 0, power = 0, damage = 0;
        for (unsigned k = 0; k < ship.beam_count; k++) beams += ship.beams[k].active != 0;
        for (unsigned k = 0; k < ship.systems->unit_count; k++) {
            power += ship.systems->units[k].power;
            damage += ship.systems->units[k].damage;
        }
        for (int value : {ship.slot, (int)(ship.flags & ~(0x2000000 | 0x18)), ship.strength, ship.cloak_level, ship.explode_tick, beams,
                          ship.exploding ? ship.explosion->animation->frame : -1, ship.shield_shown ? ship.shield_bubble->animation->frame : -1,
                          power, damage, ship.target ? ship.target->slot : -1})
            digest.number(value);
        exact(digest, ship.motion.position);
        digest.number(ship.motion.angles.yaw);
        digest.number(ship.motion.angles.pitch);
        digest.number(ship.motion.angles.roll);
    }
    for (int i = 0; i < 100; i++) {
        const TorpedoFlight &torpedo = g_torpedoes[i];
        if (torpedo.active == 0) continue;
        digest.number(torpedo.target_ship->slot);
        digest.number(torpedo.speed);
        digest.number(torpedo.lock_on != 0);
        exact(digest, torpedo.position);
    }
    int wrecks = 0;
    for (ListNode *node = g_ship_explosions; node != 0; node = node->next, wrecks++)
        for (const Vec3f &position : ((ShipExplosion *)node->data)->positions) exact(digest, position);
    Vec3f eye;
    camera_get_position(&eye);
    digest.number(g_camera->current_shot->mode);
    digest.number(g_camera_angle_x);
    digest.number(g_camera_angle_y);
    digest.number(g_camera_angle_z);
    exact(digest, eye);
    for (int i = 0; i < 9; i++) exact(digest, camera_matrix()[i]);
    digest.number(g_fight_on);
    digest.number(g_combat_state->target ? g_combat_state->target->slot : -1);
    digest.number(wrecks);
}

/** The glow of the systems and the messages of the scanner. */
void scan(Digest &digest, int view) {
    static char no_picture[64];
    g_player_sensor_view = g_target_sensor_view = (PanelSensor *)no_picture;
    scanner_draw_readout(view);
    for (int i = 0; i < 11; i++) {
        digest.number(g_scanner_line_cur[i * 3]);
        digest.number(g_scanner_line_cur[i * 3 + 1]);
    }
    for (unsigned i = 0; i < g_combat_state->ship_count; i++) {
        const ScannerMessages &log = g_scanner_msg_queue[g_combat_state->ships[i]->slot];
        for (int line = 2; line >= 0; line--) {
            int sum = 0;
            for (const char *letter = log.text[(log.first - line + 15) % 15]; *letter; letter++) sum = (sum * 31 + *letter) & 0xffffff;
            digest.number(sum);
        }
    }
}

void fight(Digest &digest) {
    CombatShip *player = g_combat_state->player;
    if (g_scanner_msg_queue == 0) scanner_messages_create();
    memset(g_scanner_msg_queue, 0, 11 * sizeof *g_scanner_msg_queue);
    scanner_queue_ship_texts();
    g_weapons_armed = 1;
    anim_set_weapons(1);
    for (int i = 0; i < 8; i++) g_space_env->gauges[i].value = 100;
    if (g_alert_level != ALERT_SHIELDS_UP) fx_set_alert_level_quiet(ALERT_SHIELDS_UP);
    prepare_camera();
    prepare_grid();
    anim_select_target(player);
    for (int step = 1; step <= STEPS && !player->destroyed; step++) {
        const int ticks = 12 + step * 7 % 23;
        g_game_clock += ticks;
        g_frame_ticks = step == 1 ? SECONDS(1) : ticks;      /* the first picture comes long after the one before */
        g_frame_seconds = g_frame_ticks / SECONDS(1.0f);
        player->systems->units[ENT_PORT_WARP].power = 0;     /* she cannot leave: that shows a film */
        command(step);
        clear_screen();
        stars_update();
        camera_update();
        spcutil_combat_step();
        if (!(player->flags & SHIP_BLOWN_UP) && !player->destroyed) texture_grid_draw();
        finish_picture();
        look(digest);
        const int sum = screen_sum();
        scan(digest, step % 2 == 0);
        if (step % 25 == 0) digest.number(sum);
    }
    if (!player->destroyed) digest.number(crt_rand());    /* this test draws no grid any more when a torpedo has just destroyed her */
}

void run(const std::vector<Field> &fields, const char *name, int difficulty) {
    Digest digest;
    g_difficulty = difficulty;
    for (const Field &field : fields) {
        prepare(field);
        g_viewscr_trigger_arg = field.screen;
        g_game_clock = (difficulty * 0x100 + field.screen + 1) * CLOCK_STEP;   /* the clock never goes back in the game */
        g_tactic_unlocked = g_tactic_locked = 0;
        g_torpedo_spread = 0;
        g_shields_raised = g_weapons_armed = 0;
        g_shields_raised_full = 1;
        g_countdown_deadline = 0;
        g_torpedo_count = 0;
        g_scanner_flags = 0;
        g_space_env->delegate_on = difficulty == DIFFICULTY_EASY;
        g_engineering_env->delegate_on = difficulty != DIFFICULTY_HARD;
        gl_reset_all_damage();
        memset(&g_player_systems->report, 0, sizeof g_player_systems->report);
        g_player_systems->report.damage_capacity = g_player_systems->report.maximum_power = 1;
        space_combat_open();
        g_ui_mode = SCREEN_ENGINEERING;                  /* the systems work, and nothing is drawn */
        if (g_combat_state->ship_count >= 2) {
            digest.number(field.screen);
            crt_srand(field.screen + difficulty);
            fight(digest);
        }
        g_ui_mode = 0;
        space_combat_close();
    }
    report(name, digest);
}
}  // namespace

void fight_test(void) {
    g_sound_enabled = 0;
    const std::vector<Field> fields = all_fields();
    run(fields, "fights_easy", DIFFICULTY_EASY);
    run(fields, "fights_normal", DIFFICULTY_NORMAL);
    run(fields, "fights_hard", DIFFICULTY_HARD);
}
