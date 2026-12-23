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
#if defined(PLATFORM_DOS)
/* the second byte of the flags: closer to the original's code here */
#define SORT_MAIN_WINDOW() ((byte *)&g_main_window.flags)[1] |= WIN_SORT >> 8
#else
#define SORT_MAIN_WINDOW() g_main_window.flags |= WIN_SORT
#endif

/** Four dword mask rows (indexed [rand()>>3 & 3][phase]) that drive the transporter dissolve effect. [inf] (DOS 0x160cb4) */
extern dword g_energize_dissolve_masks[4][7];  /**< DOS 0x160cb4 */


struct ListNode;

class Sprite;
Sprite *sprite_init(int *storage, int data, int flags);
Sprite *sprite_destroy(int sprite, int flags);
class NewwinsWindow;


/** Per-target overlay, saved animation, and bitmap buffers for the dissolve. */
struct BeamSprite {
    Sprite *overlay;
    Sprite *target;
    unsigned bitmap_bytes;
    ushort *work_bitmap;
    ushort *original_bitmap;
    int bounds;
    int width, height;
    int animation;
};

typedef char CheckBeamSpriteSize[sizeof(BeamSprite) == 0x24 ? 1 : -1];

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
/** Marks a sprite for redraw: clears draw flags 0x23c, sets 0x1c and the visible bit. */
inline void beam_prepare_draw(Sprite *sprite)
{
    sprite->flags &= ~(WIN_MOVED | WIN_FREE_SAVED | WIN_HIDDEN);
    sprite->state |= SPRITE_SHOWN;
    sprite->flags |= WIN_MOVED;
}
/** @brief Runs the transporter effect on some sprites: the overlay and its sound, then the dissolve in seven steps.
 *  @param beamOut 1 dissolves them, 0 lets them appear.
 *  @param callback called every turn, or 0.
 *  @note [asm] DOS VA 0x62be4; Mac TrekGame.ppc 0x17b63c runs the same sequence. */
void energize_run_sprite_effect(Sprite **sprites, int count, char beamOut, code *callback, signed char effect)
{
    BeamSprite *beams = (BeamSprite *)util_alloc_zeroed_array(count * sizeof(BeamSprite), "..\\bridge\\energize.cpp", 0x3b);
    srand(count);
    Sprite *overlay_template = new ("..\\bridge\\energize.cpp", 0x40) Sprite(beam_overlay_names[effect], 0);
    overlay_template->set_animation(0);
    overlay_template->state |= SPRITE_STOPPED;
    overlay_template->hide_sprite();
    overlay_template->image = 0;
    DosSample *sample = sound_load_sample(beamOut == (char)1 ? beam_samples[effect].out : beam_samples[effect].in, 0, 0);

    BeamSprite *last = beams;
    int index = 0;
    for (index = 0; index < count; index++, last++) {
        last->target = *sprites++;
        last->target->flags |= WIN_CAPTURE;
    }
    last--;
    newwins_run_window_events(&g_main_window, RUN_ONCE_NO_UPDATE);
    if (!beamOut) {
        // The DOS loop repeatedly updates the final sprite prepared above.
        for (index = 0; index < count; index++) {
            Sprite *final_target = last->target;
            final_target->state |= SPRITE_SHOWN;
            final_target->flags &= ~(WIN_HIDDEN | WIN_MOVED | WIN_FREE_SAVED);
            final_target->flags |= WIN_MOVED;
        }
    }
    g_sprite_table.update_all(SPRITES_RUN_UNHURRIED);

    for (index = 0; index < count; index++) {
            BeamSprite *beam = &beams[index];
        if (!(beam->target->state & SPRITE_SHOWN)) {
            beam->target = 0;
            continue;
        }
        beam->animation = beam->target->animation;
        beam->target->state |= SPRITE_STOPPED;
        beam->target->free_path();
        // The original does not check the allocations here.
        Sprite *overlay = new ("..\\bridge\\energize.cpp", 100) Sprite(0, 1);
        beam->overlay = overlay;
        overlay->share_file(overlay_template);
        beam->overlay->place_at(beam->target->x, beam->target->y, 0);
        SORT_MAIN_WINDOW();
        beam->overlay->layer = beam->target->layer - 1;
        Sprite *target = beam->target;
        int scale;
        int width = target->width;
        int height = target->height;
        if (height < width) {
            awaycurs_depth_scale_at(REGION_NEAREST, target->x, target->y, 0, &scale);
            beam->overlay->set_scale(scale);
        } else {
            beam->overlay->set_scale(target->scale);
        }
        beam->width = beam->target->width;
        beam->height = beam->target->height;
        beam->bitmap_bytes = beam->width * beam->height + 4;
        beam->original_bitmap = (ushort *)util_alloc_zeroed_array(beam->bitmap_bytes + SPARE_BYTES, "..\\bridge\\energize.cpp", 0x7b);
        beam->work_bitmap = (ushort *)util_alloc_zeroed_array(beam->bitmap_bytes + SPARE_BYTES, "..\\bridge\\energize.cpp", 0x7c);
        beam->target->grab_picture((short *)beam->original_bitmap, (WindowBackingStore **)&beam->bounds);
        if (!beamOut)
            beam->target->hide_sprite();
    }
    if (sample)
        sound_play(sample, g_sound_volume);

    for (;;) {
        for (index = 0; index < count; index++) {
            BeamSprite *beam = &beams[index];
            if (beam->target && !(beam->overlay->state & SPRITE_STOPPED))
                break;
        }
        if (index != count) {
            REFRESH_BEAM();
            continue;
        }
        break;
    }

    for (index = 0; index < count; index++) {
            BeamSprite *beam = &beams[index];
        if (beam->target) {
            beam->overlay->set_animation(1);
            beam->overlay->state &= ~(SPRITE_STOPPED | SPRITE_WAITING);
            beam_prepare_draw(beam->overlay);
            beam_prepare_draw(beam->target);
        }
    }

    int phase;
    int phase_step;
    if (!beamOut) {
        phase = 0;
        phase_step = 1;
    } else {
        phase_step = -1;
        phase = PHASES - 1;
    }
    for (int phase_count = 0; phase_count < PHASES; phase_count++, phase += phase_step) {
        dword deadline = diff_game_clock() + PHASE_UNITS;
        int mask_phase = phase;
        do {
            for (index = 0; index < count; index++) {
            BeamSprite *beam = &beams[index];
                if (beam->target) {
                    memcpy(beam->work_bitmap, beam->original_bitmap, beam->bitmap_bytes);
                    // The bitmap starts with two 16-bit dimensions followed by its pixels.
                    short *dimensions = (short *)beam->work_bitmap;
                    byte *pixels = (byte *)(dimensions + 2);
                    byte *end = (byte *)dimensions + beam->bitmap_bytes;
                    for (int y = 0; y < dimensions[1]; y += MASK_SIDE) {
                        for (int x = 0; x < dimensions[0]; x += MASK_SIDE) {
                            dword mask = g_energize_dissolve_masks[(rand() >> 3) & 3][phase];
                            for (int b = 0, row = y; b != MASK_SIDE * MASK_SIDE; b += MASK_SIDE, row++) {
                                for (int bit = b, col = x; col != x + MASK_SIDE; col++, bit++) {
                                    if (mask & (1UL << bit)) {
                                        byte *pixel = pixels + row * dimensions[0] + col;
                                        if (end > pixel)
                                            *pixel = TRANSPARENT_COLOR;
                                    }
                                }
                            }
                        }
                    }
                    beam->target->set_image((short *)beam->work_bitmap);
                }
            }
            REFRESH_BEAM();
        } while ((long)(diff_game_clock() - deadline) < 0);
    }
    while (sample && sound_is_playing(sample)) {
        REFRESH_BEAM();
    }

    for (index = 0; index < count; index++) {
            BeamSprite *beam = &beams[index];
        if (beam->target) {
            beam->target->set_image(0);
            beam->target->state |= SPRITE_SHOWN;
            beam->target->flags &= ~(WIN_HIDDEN | WIN_MOVED | WIN_FREE_SAVED);
            beam->target->flags |= WIN_MOVED;
            beam->target->set_animation(beam->animation);
            beam->target->state &= ~(SPRITE_STOPPED | SPRITE_WAITING);
            if (beam->overlay)
                util_free(sprite_destroy((int)beam->overlay, 0));  // closer to the original than `delete`
            util_free(beam->original_bitmap);
            util_free(beam->work_bitmap);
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
