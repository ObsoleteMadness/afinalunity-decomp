/** @file energize.cpp
 *  @brief Runs the transporter effect for a list of sprites.
 *  @compile optimised
 */
#include "codes.h"
#include "regions.h"
#include "platform.h"
#include "diff.h"
#include "energize.h"
#include "sprite.h"
#include "sprite_table.h"

#include <stdlib.h>
#include <string.h>
#include "colors.h"
#include "awaycurs.h"
#include "newwins.h"
#include "resmgr.h"
#include "sounds.h"
#include "util.h"
#define SPARE_BYTES 0x20
#define PHASES 7                         /**< steps of the dissolve */
#define PHASE_UNITS 60                   /**< clock units a step lasts */
#define MASK_SIDE 4                      /**< a mask hides some pixels of a square of 4 x 4 */
#define SPRITES_RUN_UNHURRIED 5         /**< as in sprite.cpp */

/** Sound volume setting (read by sound_get_volume / shiploop_get_sound_volume). Lives in the INI/options data area. [asm] (DOS 0x102ac4) */
extern int g_sound_volume;  /**< DOS 0x102ac4 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */

/** Four dword mask rows (indexed [rand()>>3 & 3][phase]) that drive the transporter dissolve effect. [inf] (DOS 0x160cb4) */
extern dword g_energize_dissolve_masks[4][7];  /**< DOS 0x160cb4 */


struct ListNode;

class Sprite;
Sprite *sprite_init(int *storage, int data, int flags);
class NewwinsWindow;


/** Per-target overlay, saved animation, and bitmap buffers for the dissolve. */
struct BeamSprite {
    Sprite *overlay;
    Sprite *target;
    unsigned bitmap_bytes;
    ushort *work_bitmap;
    ushort *original_bitmap;
    WindowBackingStore *bounds;
    int width, height;
    int animation;
};

typedef char CheckBeamSpriteSize[sizeof(BeamSprite) == 0x10 + 5 * sizeof(void *) ? 1 : -1];

/** The overlay sprite of each effect: "teffect.spr" and "chodbeam.spr". */
extern char *beam_overlay_names[];    /**< DOS 0x160d24 */
/** One lookup entry per effect ("beamin.rac", "beamout.rac"; "acid.rac" twice), with the two beam directions side by side. */
struct BeamSounds {
    char *out;
    char *in;
};
extern BeamSounds beam_samples[];          /**< DOS 0x160d2c */

/** One turn of the game while the effect runs. */
#define REFRESH_BEAM() \
    newwins_run_window_events(&g_main_window, RUN_ONCE); \
    if (callback) callback(); \
    screen_update_frame()
/* The accessors of Sprite and NewwinsWindow, inline as this optimised module had them (elsewhere they are compiled as functions: sprite.cpp, newwins.cpp). */
inline int get_flags(Sprite *sprite) { return sprite->state; }
inline int get_animation(Sprite *sprite) { return sprite->animation; }
inline int get_layer(Sprite *sprite) { return sprite->layer; }
inline int get_width(Sprite *sprite) { return sprite->width; }
inline int get_height(Sprite *sprite) { return sprite->height; }
inline int get_x(Sprite *sprite) { return sprite->x; }
inline int get_y(Sprite *sprite) { return sprite->y; }
inline int get_scale(Sprite *sprite) { return sprite->scale; }
inline void set_layer(Sprite *sprite, int layer)
{
    sprite->layer = layer;
    g_main_window.flags |= WIN_SORT;
}
inline void show_sprite(Sprite *sprite)
{
    sprite->state |= SPRITE_SHOWN;
#if defined(PLATFORM_DOS)
    *(long *)&sprite->flags &= ~(WIN_FREE_SAVED | WIN_HIDDEN);     /* a signed word here */
#else
    sprite->flags &= ~(WIN_FREE_SAVED | WIN_HIDDEN);
#endif
    sprite->flags |= WIN_MOVED;
}
/** @brief Runs the transporter effect on some sprites: the overlay and its sound, then the dissolve in seven steps.
 *  @param beamOut 1 dissolves them, 0 lets them appear.
 *  @param callback called every turn, or 0.
 *  @note [asm] DOS VA 0x62be4; Mac TrekGame.ppc 0x17b63c runs the same sequence. */
void energize_run_sprite_effect(Sprite **sprites, int count, char beamOut, void (*callback)(void), signed char effect)
{
    byte *pixel;
    int y;
    int index;
    AudioSample *sample;
    Sprite *overlay_template;
    int row;
    BeamSprite *beams;
    int scale;
    int phase_count;
    short *dimensions;
    byte *pixels;
    BeamSprite *beam;
    Sprite *overlay;
    beams = (BeamSprite *)util_alloc_zeroed_array(count * sizeof(BeamSprite), "..\\bridge\\energize.cpp", 0x3b);
    srand(count);
    overlay_template = new ("..\\bridge\\energize.cpp", 0x40) Sprite(beam_overlay_names[effect], 0);
    overlay_template->set_animation(0);
    overlay_template->state |= SPRITE_STOPPED;
    overlay_template->hide_sprite();
    overlay_template->image = 0;
    sample = sound_load_sample(beamOut == (char)1 ? beam_samples[effect].out : beam_samples[effect].in, 0, 0);

    for (index = 0; index < count; index++) {
        beam = &beams[index];
        beam->target = *sprites++;
        beam->target->flags |= WIN_CAPTURE;
    }
    newwins_run_window_events(&g_main_window, RUN_ONCE_NO_UPDATE);
    if (!beamOut) {
        // The DOS loop repeatedly updates the final sprite prepared above.
        for (index = 0; index < count; index++) {
            show_sprite(beam->target);
        }
    }
    g_sprite_table.update_all(SPRITES_RUN_UNHURRIED);

    for (index = 0; index < count; index++) {
        beam = &beams[index];
        if (!(get_flags(beam->target) & SPRITE_SHOWN)) {
            beam->target = 0;
            continue;
        }
        beam->animation = get_animation(beam->target);
        beam->target->state |= SPRITE_STOPPED;
        beam->target->free_path();
        // The original does not check the allocations here.
        overlay = new ("..\\bridge\\energize.cpp", 100) Sprite(0, 1);
        beam->overlay = overlay;
        overlay->share_file(overlay_template);
        beam->overlay->place_at(beam->target->x, beam->target->y, 0);
        set_layer(beam->overlay, get_layer(beam->target) - 1);
        if (get_width(beam->target) > get_height(beam->target)) {
            awaycurs_depth_scale_at(REGION_NEAREST, get_x(beam->target), get_y(beam->target), 0, &scale);
            beam->overlay->set_scale(scale);
        } else {
            beam->overlay->set_scale(get_scale(beam->target));
        }
        beam->width = beam->target->width;
        beam->height = beam->target->height;
        beam->bitmap_bytes = beam->width * beam->height + 4;
        beam->original_bitmap = (ushort *)util_alloc_zeroed_array(beam->bitmap_bytes + SPARE_BYTES, "..\\bridge\\energize.cpp", 0x7b);
        beam->work_bitmap = (ushort *)util_alloc_zeroed_array(beam->bitmap_bytes + SPARE_BYTES, "..\\bridge\\energize.cpp", 0x7c);
        beam->target->grab_picture((short *)beam->original_bitmap, &beam->bounds);
        if (!beamOut)
            beam->target->hide_sprite();
    }
    if (sample)
        sound_play(sample, g_sound_volume);

    for (;;) {
        for (index = 0; index < count; index++) {
            beam = &beams[index];
            if (beam->target && !(get_flags(beam->overlay) & SPRITE_STOPPED))
                break;
        }
        if (index == count) {
            // Every overlay has stopped: dissolve the sprites.
            index = 0;
            while (index < count) {
                beam = &beams[index];
                if (beam->target) {
                    beam->overlay->set_animation(1);
                    beam->overlay->state &= ~(SPRITE_STOPPED | SPRITE_WAITING);
                    show_sprite(beam->overlay);
                    show_sprite(beam->target);
                }
                index++;
            }

            byte *end;
            dword deadline;
            int phase;
            int phase_step;
            int col;
            int x;
            dword mask;
            if (beamOut == (char)0) {
                phase = 0;
                phase_step = 1;
            } else {
                phase = PHASES - 1;
                phase_step = -1;
            }
            for (phase_count = 0; phase_count < PHASES; phase_count++, phase += phase_step) {
                deadline = diff_game_clock() + PHASE_UNITS;
                do {
                    for (index = 0; index < count; index++) {
                        if (beams[index].target) {
                            memcpy(beams[index].work_bitmap, beams[index].original_bitmap, beams[index].bitmap_bytes);
                            // The bitmap starts with two 16-bit dimensions followed by its pixels.
                            dimensions = (short *)beams[index].work_bitmap;
                            pixels = (byte *)(dimensions + 2);
                            end = (byte *)dimensions + beams[index].bitmap_bytes;
                            for (y = 0; y < dimensions[1]; y += MASK_SIDE) {
                                for (x = 0; x < dimensions[0]; x += MASK_SIDE) {
                                    mask = g_energize_dissolve_masks[(rand() >> 3) & 3][phase];
                                    for (row = 0; row < MASK_SIDE; row++) {
                                        for (col = 0; col < MASK_SIDE; col++) {
                                            if (mask & (1 << (row * MASK_SIDE + col))) {
                                                pixel = pixels + (y + row) * dimensions[0] + (x + col);
                                                if (pixel < end)
                                                    *pixel = TRANSPARENT_COLOR;
                                            }
                                        }
                                    }
                                }
                            }
                            beams[index].target->set_image((short *)beams[index].work_bitmap);
                        }
                    }
                    REFRESH_BEAM();
                } while ((long)(diff_game_clock() - deadline) < 0);
            }
            break;
        }
        REFRESH_BEAM();
    }
    while (sample && sound_is_playing(sample)) {
        REFRESH_BEAM();
    }

    for (index = 0; index < count; index++) {
        if (beams[index].target) {
            beams[index].target->set_image(0);
            show_sprite(beams[index].target);
            beams[index].target->set_animation(beams[index].animation);
            beams[index].target->state &= ~(SPRITE_STOPPED | SPRITE_WAITING);
            delete beams[index].overlay;
            util_free(beams[index].original_bitmap);
            util_free(beams[index].work_bitmap);
        }
    }
    util_free(beams);
    delete overlay_template;
    if (sample)
        sound_free_sample(sample);
}

/* ---- the globals that this module owns ---- */
dword g_energize_dissolve_masks[4][7] = {{0xffff, 0xfbef, 0xdf6b, 0x3869, 0x8142, 1040}, {0xffff, 0xfd7f, 0xbf6d, 0xc169, 6180, 640},
    {0xffff, 0xfebf, 0xb6fd, 0x9683, 9240, 320}, {0xffff, 0xf7df, 0xd6fb, 0x961c, 0x4281, 2080}};
char *beam_overlay_names[2] = {"teffect.spr", "chodbeam.spr"};
BeamSounds beam_samples[2] = {{"beamout.rac", "beamin.rac"}, {"acid.rac", "acid.rac"}};
