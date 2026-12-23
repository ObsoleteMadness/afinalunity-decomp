/** @file energize.cpp
 *  @brief Runs the transporter effect for a list of sprites.
 *  [asm] DOS STTNG.OVL 0x62be4. [dec] Mac TrekGame.ppc 0x17b63c.
 *  The Mac version uses the same sequence with its platform clock and sprite services.
 *  @compile optimised
 */
#include "codes.h"
#include "platform.h"
#include "diff.h"
#include "energize.h"
#include "sprite.h"

#include <stdlib.h>
#include <string.h>
#include "colors.h"
#define SPRITES_RUN_UNHURRIED 5         /**< as in sprite.cpp */

/** Sound volume setting (read by sound_get_volume / shiploop_get_sound_volume). Lives in the INI/options data area. [asm] (DOS 0x102ac4) */
extern dword g_sound_volume;  /**< DOS 0x102ac4 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */
extern byte g_main_window_flags;  /**< DOS 0x18aa59: the second byte of g_main_window.flags */

/** Four dword mask rows (indexed [rand()>>3 & 3][phase]) that drive the transporter dissolve effect. [inf] (DOS 0x160cb4) */
extern dword g_energize_dissolve_masks[4][7];  /**< DOS 0x160cb4 */

/** Flag byte inside the main window record (+0x15); energize ORs 0x40 into it. [inf] (DOS 0x18aa59) */


/** Sprite list/manager passed to sprite_update_all. [inf] (DOS 0x20fa10) */
extern byte g_sprite_list;  /**< DOS 0x20fa10 */

struct ListNode;

void *util_alloc_zeroed_array(size_t bytes, char *file, int line);
void *util_alloc_zeroed(size_t bytes, int file, int line);
void util_free(void *ptr);
class Sprite;
Sprite *sprite_init(int *storage, int data, int flags);
Sprite *sprite_destroy(int sprite, int flags);
void sprite_update_all(void *table, int mode);
void screen_update_frame(void);
class NewwinsWindow;
int newwins_run_window_events(NewwinsWindow *window, int mode);
int awaycurs_depth_scale_at(int mode, int x, int y, int *region, int *scale);
DosSample *sound_load_sample(char *filename, char decode, signed char loop);
void sound_play(DosSample *handle, int volume);
char sound_is_playing(DosSample *handle);
void sound_free_sample(DosSample *handle);


static const char sourceFile[] = "..\\bridge\\energize.cpp";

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

enum SpriteField {
    DrawOrder = 0x10, DrawFlags = 0x14, Status = 0x38,
    ScreenX = 0x50, ScreenY = 0x52, Width = 0x54, Height = 0x56,
    Frame = 0x58, Animation = 0x8c, Scale = 0x98
};

static int &spriteInt(Sprite *sprite, SpriteField field)
{
    return *(int *)((byte *)sprite + field);
}

#if defined(PLATFORM_MAC)
typedef unsigned int SpriteStatus;
#else
typedef byte SpriteStatus;
#endif

static SpriteStatus &spriteStatus(Sprite *sprite)
{
    return *(SpriteStatus *)((byte *)sprite + Status);
}

#if !defined(PLATFORM_DOS)
static void prepareDraw(Sprite *sprite)
{
#if defined(PLATFORM_MAC)
    int &flags = spriteInt(sprite, DrawFlags);
    flags = (flags & ~0x220) | 0x1c;
#else
    ushort &flags = *(ushort *)((byte *)sprite + DrawFlags);
    flags = (flags & 0xfdc3) | 0x1c;
#endif
    spriteStatus(sprite) |= 1;
}

static void pumpEffect(code *callback)
{
    newwins_run_window_events(int&g_main_window, 0);
    if (callback)
        callback();
    screen_update_frame();
}

static void drawEffect(BeamSprite &beam, int phase)
{
    memcpy(beam.work_bitmap, beam.original_bitmap, beam.bitmap_bytes);
    const int width = (short)beam.work_bitmap[0];
    const int height = beam.work_bitmap[1];
    byte *pixels = beam.work_bitmap + 2;
    const unsigned pixelCount = beam.bitmap_bytes - 4;
    for (int y = 0; y < height; y += 4) {
        for (int x = 0; x < width; x += 4) {
            dword mask = g_energize_dissolve_masks[(rand() >> 3) & 3][phase];
            for (int row = 0; row < 4; ++row) {
                for (int col = 0; col < 4; ++col) {
                    unsigned offset = (y + row) * width + x + col;
                    if ((mask & (1UL << (row * 4 + col))) && offset < pixelCount)
                        pixels[offset] = TRANSPARENT_COLOR;
                }
            }
        }
    }
    beam.target->set_image(beam.work_bitmap);
}

#endif

#if defined(PLATFORM_DOS)

/** DOS transporter resources indexed by effect and direction. */
extern char *beam_overlay_names[];    /**< DOS 0x160d24 */
/** One lookup entry per effect, with the two beam directions stored side by side. */
struct BeamSoundPair {
    char *sample;
    char *otherDirection;
};
extern BeamSoundPair beam_out_samples[];   /**< DOS 0x160d2c */
extern BeamSoundPair beam_in_samples[];    /**< DOS 0x160d30 */

#define DOS_BEAM_REFRESH() \
    newwins_run_window_events(&g_main_window, RUN_ONCE); \
    if (callback) callback(); \
    screen_update_frame()
/** Marks a sprite for redraw: clears draw flags 0x23c, sets 0x1c and the visible bit. */
inline void beamPrepareDraw(Sprite *sprite)
{
    sprite->flags &= ~(WIN_MOVED | WIN_FREE_SAVED | WIN_HIDDEN);
    sprite->state |= SPRITE_SHOWN;
    sprite->flags |= WIN_MOVED;
}
/** Play the DOS transporter overlay, dissolve, and audio for the selected sprites. */
void energize_run_sprite_effect(Sprite **sprites, int count, char beamOut, code *callback, signed char effect)
{
    BeamSprite *beams = (BeamSprite *)util_alloc_zeroed_array(count * sizeof(BeamSprite), "..\\bridge\\energize.cpp", 0x3b);
    srand(count);
    Sprite *overlay_template = new ("..\\bridge\\energize.cpp", 0x40) Sprite(beam_overlay_names[effect], 0);
    overlay_template->set_animation(0);
    overlay_template->state |= SPRITE_STOPPED;
    overlay_template->hide_sprite();
    overlay_template->image = 0;
    // The two direction tables start one pointer apart and use the same stride.
    DosSample *sample = sound_load_sample(beamOut == (char)1 ? beam_out_samples[effect].sample : beam_in_samples[effect].sample, 0, 0);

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
    sprite_update_all(&g_sprite_list, SPRITES_RUN_UNHURRIED);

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
        g_main_window_flags |= WIN_SORT >> 8;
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
        beam->original_bitmap = (ushort *)util_alloc_zeroed_array(beam->bitmap_bytes + 0x20, "..\\bridge\\energize.cpp", 0x7b);
        beam->work_bitmap = (ushort *)util_alloc_zeroed_array(beam->bitmap_bytes + 0x20, "..\\bridge\\energize.cpp", 0x7c);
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
            DOS_BEAM_REFRESH();
            continue;
        }
        break;
    }

    for (index = 0; index < count; index++) {
            BeamSprite *beam = &beams[index];
        if (beam->target) {
            beam->overlay->set_animation(1);
            beam->overlay->state &= ~(SPRITE_STOPPED | SPRITE_WAITING);
            beamPrepareDraw(beam->overlay);
            beamPrepareDraw(beam->target);
        }
    }

    int phase;
    int phase_step;
    if (!beamOut) {
        phase = 0;
        phase_step = 1;
    } else {
        phase_step = -1;
        phase = 6;
    }
    for (int phase_count = 0; phase_count < 7; phase_count++, phase += phase_step) {
        dword deadline = diff_game_clock() + 60;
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
                    for (int y = 0; y < dimensions[1]; y += 4) {
                        for (int x = 0; x < dimensions[0]; x += 4) {
                            dword mask = g_energize_dissolve_masks[(rand() >> 3) & 3][phase];
                            for (int b = 0, row = y; b != 16; b += 4, row++) {
                                for (int bit = b, col = x; col != x + 4; col++, bit++) {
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
            DOS_BEAM_REFRESH();
        } while ((long)(diff_game_clock() - deadline) < 0);
    }
    while (sample && sound_is_playing(sample)) {
        DOS_BEAM_REFRESH();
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

#undef DOS_BEAM_REFRESH
#else
void energize_run_sprite_effect(Sprite **sprites, int count, char beamOut, code *callback, signed char effect)
{
    static char *const overlayNames[] = {"teffect.spr", "chodbeam.spr"};
    static char *const sampleNames[][2] = {
        {"beamin.rac", "beamout.rac"}, {"acid.rac", "acid.rac"}
    };
    if (count < 0 || effect >= sizeof(overlayNames) / sizeof(*overlayNames))
        return;

    BeamSprite *beams = (BeamSprite *)util_alloc_zeroed_array(count * sizeof(*beams), (char *)sourceFile, 0x3b);
    if (count && !beams)
        return;
    srand(count);
    int *storage = util_alloc_zeroed(sizeof(Sprite), sourceFile, 0x40);
    if (!storage) {
        util_free(beams);
        return;
    }
    Sprite *overlay_template = sprite_init(storage, overlayNames[effect], 0);
    overlay_template->set_animation(0);
    spriteStatus(overlay_template) |= 4;
    overlay_template->hide_sprite();
    spriteInt(overlay_template, Frame) = 0;
    DosSample *sample = sound_load_sample(sampleNames[effect][beamOut == 1], 0, 0);

    int i;
    for (i = 0; i < count; ++i) {
        beams[i].target = sprites[i];
        spriteInt(beams[i].target, DrawFlags) |= 0x10;
    }
    newwins_run_window_events(int&g_main_window, 5);
    if (!beamOut && count) {
        // Both binaries repeatedly update the final entry from the loop above.
        Sprite *last = beams[count - 1].target;
        prepareDraw(last);
    }
    sprite_update_all(&g_sprite_list, SPRITES_RUN_UNHURRIED);

    for (i = 0; i < count; ++i) {
        BeamSprite &beam = beams[i];
        Sprite *target = beam.target;
        if (!(spriteStatus(target) & 1)) {
            beam.target = 0;
            continue;
        }
        beam.animation = spriteInt(target, Animation);
        SpriteStatus status = spriteStatus(target);
        spriteStatus(target) |= 4;
        target->free_path();

        storage = util_alloc_zeroed(sizeof(Sprite), sourceFile, 100);
        if (!storage) {
            spriteStatus(target) = status;
            beam.target = 0;
            continue;
        }
        beam.overlay = sprite_init(storage, 0, 1);
        beam.overlay->share_file(overlay_template);
        beam.overlay->place_at(target->x, target->y, 0);
        spriteInt(beam.overlay, DrawOrder) = spriteInt(target, DrawOrder) - 1;
#if defined(PLATFORM_MAC)
        spriteInt(&g_main_window, DrawFlags) |= 0x4000;
#else
        g_main_window_flags |= WIN_SORT >> 8;
#endif
        if (target->height < target->width) {
            int scale;
            awaycurs_depth_scale_at(REGION_NEAREST, target->x, target->y, 0, &scale);
            beam.overlay->set_scale(scale);
        } else {
            beam.overlay->set_scale(spriteInt(target, Scale));
        }
        beam.width = target->width;
        beam.height = target->height;
        beam.bitmap_bytes = beam.width * beam.height + 4;
        beam.original_bitmap = util_alloc_zeroed_array(beam.bitmap_bytes + 0x20, sourceFile, 0x7b);
        beam.work_bitmap = util_alloc_zeroed_array(beam.bitmap_bytes + 0x20, sourceFile, 0x7c);
        if (!beam.original_bitmap || !beam.work_bitmap) {
            util_free(sprite_destroy(beam.overlay, 0));
            util_free(beam.original_bitmap);
            util_free(beam.work_bitmap);
            spriteStatus(target) = status;
            beam.target = 0;
            continue;
        }
        target->grab_picture(beam.original_bitmap, &beam.bounds);
        if (!beamOut)
            target->hide_sprite();
    }
    if (sample)
        sound_play(sample, g_sound_volume);

    for (;;) {
        i = 0;
        while (i < count && (!beams[i].target || (spriteStatus(beams[i].overlay) & 4)))
            ++i;
        if (i == count)
            break;
        pumpEffect(callback);
    }
    for (i = 0; i < count; ++i) {
        BeamSprite &beam = beams[i];
        if (beam.target) {
            beam.overlay->set_animation(1);
            spriteStatus(beam.overlay) &= ~0x24;
            prepareDraw(beam.overlay);
            prepareDraw(beam.target);
        }
    }
    for (int step = 0; step < 7; ++step) {
        int phase = beamOut ? 6 - step : step;
        dword deadline = diff_game_clock() + 60;
        do {
            for (i = 0; i < count; ++i) {
                if (beams[i].target)
                    drawEffect(beams[i], phase);
            }
            pumpEffect(callback);
        } while ((diff_game_clock() - deadline) < 0);
    }
    while (sample && sound_is_playing(sample))
        pumpEffect(callback);

    for (i = 0; i < count; ++i) {
        BeamSprite &beam = beams[i];
        if (beam.target) {
            beam.target->set_image(0);
            prepareDraw(beam.target);
            beam.target->set_animation(beam.animation);
            spriteStatus(beam.target) &= ~0x24;
            util_free(sprite_destroy(beam.overlay, 0));
            util_free(beam.original_bitmap);
            util_free(beam.work_bitmap);
        }
    }
    util_free(beams);
    util_free(sprite_destroy(overlay_template, 0));
    if (sample)
        sound_free_sample(sample);
}
#endif
