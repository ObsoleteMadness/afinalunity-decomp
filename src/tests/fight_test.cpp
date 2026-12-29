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

extern "C" int g_canvas_width, g_canvas_height;
extern T3DANIM *g_explosion_anim_table[4];
extern int g_billboard_count;
void fx_restore_textures(CombatShip *ship);
void fx_apply_damage_textures(CombatShip *ship);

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
        if (SDL_strcasecmp(object->name, "enter") == 0) object->entries[ENT_USE] = 0;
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
            if (active && SDL_strcasecmp(object->name, "enterprise") == 0) found = true;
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

/** A pattern in the view of space, on which the transparent things can be seen. */
void clear_view() {
    byte *pixels = (byte *)g_frame_buffer + 0x17 * 640 + 0x13f;
    for (int row = 0; row < g_canvas_height; row++)
        for (int column = 0; column < g_canvas_width; column++) pixels[row * 640 + column] = (byte)(row * 13 + column * 7);
    lib3d_frame_begin();
}

int view_sum() {
    const byte *pixels = (const byte *)g_frame_buffer + 0x17 * 640 + 0x13f;
    unsigned sum = 1;
    for (int row = 0; row < g_canvas_height; row++)
        for (int column = 0; column < g_canvas_width; column++) sum = sum * 31 + pixels[row * 640 + column];
    return sum & 0xffffff;
}

/** Whether an effect has begun: its first step sets the time. */
bool is_seen(const AnimTexture *animation) { return animation && animation->frame_tick != 0; }

/** Draws an effect with the picture that it already has: another ship's may be in the material that they share. */
void draw_effect(ShipBillboard *board) {
    if (board->animation->slot) *board->animation->slot = board->animation->bitmap;
    object_draw(board->object);
}

/** Whether the shield's hit came from a ship that is still there.  After a torpedo's hit the shield turns to the place of the torpedo, which is
 *  freed at once: what is read there is chance. */
bool has_source(const CombatShip *ship) {
    for (unsigned i = 0; i < g_combat_state->ship_count; i++)
        if (ship->shield_bubble->hit_position == &g_combat_state->ships[i]->motion.position) return true;
    return false;
}

/** The ships, explosions and shields of a battle after a picture.  Torpedoes and beams share a model, and wrecks fade the ships' materials:
 *  the other tests have those. */
int draw_battle() {
    clear_view();
    for (unsigned i = 0; i < g_combat_state->ship_count; i++) fx_restore_textures(g_combat_state->ships[i]);
    for (unsigned i = 0; i < g_combat_state->ship_count; i++) {
        CombatShip *ship = g_combat_state->ships[i];
        if (ship->destroyed) continue;
        if (ship->cloak_level != CLOAK_FULL) {
            fx_apply_damage_textures(ship);
            object_draw(ship->model);
            fx_restore_textures(ship);
        }
        if (ship->exploding && is_seen(ship->explosion->animation)) {
            vec_to_renderer(&ship->explosion->object->pos, &ship->explosion->position);
            draw_effect(ship->explosion);
        }
        if (ship->shield_shown && is_seen(ship->shield_bubble->animation) && has_source(ship)) draw_effect(ship->shield_bubble);
    }
    return view_sum();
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
    static PanelSensor no_picture;
    g_player_sensor_view = g_target_sensor_view = &no_picture;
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

void fight(Digest &digest, Digest &views) {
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
        if (step % 25 == 0) views.number(draw_battle());
        scan(digest, step % 2 == 0);
        if (step % 25 == 0) digest.number(sum);
    }
    if (!player->destroyed) digest.number(crt_rand());    /* this test draws no grid any more when a torpedo has just destroyed her */
}

void run(const std::vector<Field> &fields, const char *name, int difficulty) {
    Digest digest, views;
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
        g_billboard_count = 0;                           /* or the first wreck may end the game, see original-bugs.md */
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
            fight(digest, views);
        }
        g_ui_mode = 0;
        space_combat_close();
    }
    report(name, digest);
    report((std::string("views_") + name).c_str(), views);
}

/** An object of the models' library, at a place and in an attitude, before a turned camera. */
void show(Digest &digest, Object3D *object, float distance, int turn) {
    Vec3f eye = {100.0f, -distance, 50.0f}, place = {90.0f, 7.0f * turn, 30.0f};
    camera_set_position(&eye);
    camera_set_angles((turn * 40) & ANGLE_MASK, (turn * 25) & ANGLE_MASK, (turn * 700) & ANGLE_MASK);
    vec_to_renderer(&object->pos, &place);
    object_set_angles(object, turn * 2100 + 300, turn * 900 + 100, turn * 500);
    clear_view();
    object_draw(object);
    digest.number(view_sum());
}

/** Every class of ship near and far, whole, damaged and fading, its debris, and the pictures of the effects. */
void models() {
    static const char *const endings[6] = {".pc1", ".pc2", ".pc3", ".pc4", ".pc5", ".pc6"};
    Digest digest;
    std::vector<int> seen;
    g_difficulty = DIFFICULTY_NORMAL;
    for (const Field &field : all_fields()) {
        prepare(field);
        g_viewscr_trigger_arg = field.screen;
        space_combat_open();
        for (unsigned i = 0; i < g_combat_state->ship_count; i++) {
            CombatShip *ship = g_combat_state->ships[i];
            if (std::find(seen.begin(), seen.end(), ship->ship_class) != seen.end()) continue;
            seen.push_back(ship->ship_class);
            digest.number(ship->ship_class);
            const Vec3f place = ship->motion.position;
            fx_restore_textures(ship);
            ship->cloak_level = 0;
            for (int turn = 0; turn < 8; turn++) show(digest, ship->model, ship->radius * (turn % 4 + 1) * 0.6f, turn);
            show(digest, ship->model, (float)ship->model->lods[0].distance + 500, 1);
            show(digest, ship->model, 250500, 1);
            for (int level = 0x444; level < CLOAK_FULL; level += 0x444 * 4) {
                fx_set_cloak_level(ship, level);
                show(digest, ship->model, ship->radius * 2, level / 0x444);
            }
            fx_set_cloak_level(ship, 0);
            if (ship->damage_effects) {
                for (int scar = 0; scar < ship->damage_effects->count; scar++) fx_apply_damage_texture(ship, scar);
                for (int turn = 0; turn < 4; turn++) show(digest, ship->model, ship->radius * 2, turn * 2);
                fx_restore_textures(ship);
            }
            for (int piece = 0; piece < 6; piece++) {
                const bool own = (ship->flags & SHIP_HAS_DEBRIS_MODELS) != 0;
                char file[20];
                strcpy(file, own ? ship->name : "generic");
                strcat(file, endings[piece]);
                ObjectRec levels[2] = {};
                Object3D object = {};
                levels[0].distance = 375000;
                levels[0].model = model_load(file);
                levels[0].model->materials = ship->model->lods->model->materials;
                object.lods = levels;
                if (!own) menu_scale_model(&object, ship->radius / g_combat_state->player->radius);
                show(digest, &object, ship->radius * 2, piece);
                levels[0].model->materials = 0;
                model_release(levels[0].model);
            }
            ship->motion.position = place;
        }
        g_ui_mode = 0;
        space_combat_close();
    }
    report("space_models", digest);
}

/** The effects of the first battle, picture by picture. */
void effects() {
    Digest digest;
    const std::vector<Field> fields = all_fields();
    g_difficulty = DIFFICULTY_NORMAL;
    prepare(fields[0]);
    g_viewscr_trigger_arg = fields[0].screen;
    space_combat_open();
    CombatShip *ship = g_combat_state->player;
    struct { ShipBillboard *board; T3DANIM *source; const char *name; } boards[] = {
        {ship->shield_bubble, ship->shield_bubble->source, "SHIELD.LBM"}, {ship->explosion, g_explosion_anim_table[0], "BOOM.LBM"}};
    for (auto &effect : boards) {
        AnimTexture *animation = texture_anim_create(effect.source, "test");
        texture_bind_animation(effect.board->object, animation, (char *)effect.name);
        for (int frame = 0; frame < effect.source->frame_count; frame += 3) {
            animation->frame = frame;
            texture_anim_step(animation);
            show(digest, effect.board->object, 500.0f + frame * 40, frame % 5);
        }
        animation->slot = 0;
        texture_anim_free(animation);
    }
    AnimTexture *beam = texture_anim_create(ship->beam_frames, "test");
    texture_bind_animation(ship->beams[0].object, beam, (char *)"PHASER1.LBM");
    for (int turn = 0; turn < 12; turn++) {
        Vec3f *end = (Vec3f *)ship->beams[0].object->lods->model->polys->data;
        end->x = turn * 300.0f - 1500;
        end->y = turn * 170.0f - 800;
        end->z = 3000.0f - turn * 500;
        beam->frame = turn % ship->beam_frames->frame_count;
        texture_anim_step(beam);
        show(digest, ship->beams[0].object, 400, turn % 4);
    }
    for (int turn = 0; turn < 4; turn++) {
        ship->torpedo_animation->frame = turn % ship->torpedo_frames->frame_count;
        texture_anim_step(ship->torpedo_animation);
        show(digest, ship->torpedo_object, 300.0f + turn * 700, turn);
    }
    beam->slot = 0;
    texture_anim_free(beam);
    space_combat_close();
    report("space_effects", digest);
}
}  // namespace

void fight_test(void) {
    g_sound_enabled = 0;
    models();
    effects();
    const std::vector<Field> fields = all_fields();
    run(fields, "fights_easy", DIFFICULTY_EASY);
    run(fields, "fights_normal", DIFFICULTY_NORMAL);
    run(fields, "fights_hard", DIFFICULTY_HARD);
}
