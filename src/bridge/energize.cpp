/** @file energize.cpp
 *  @brief Runs the transporter effect for a list of sprites.
 *  [asm] DOS STTNG.OVL 0x62be4. [dec] Mac TrekGame.ppc 0x17b63c.
 *  The Mac version uses the same sequence with its platform clock and sprite services.
 *  @compile optimised
 */
#include "platform.h"
#include "diff.h"
#include "energize.h"
#include "sprite.h"

#include <stdlib.h>
#include <string.h>

/** Sound volume setting (read by sound_get_volume / shiploop_get_dat_102ac4). Lives in the INI/options data area. [asm] Was Ghidra DAT_00102ac4 (DOS 0x102ac4). */
#define g_sound_volume (DAT_00102ac4)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Four dword mask rows (indexed [rand()>>3 & 3][phase]) that drive the transporter dissolve effect. [inf] Was Ghidra DAT_00160cb4 (DOS 0x160cb4). */
#define g_energize_dissolve_masks (DAT_00160cb4)

/** Flag byte inside the main window record (+0x15); energize ORs 0x40 into it. [inf] Was Ghidra DAT_0018aa59 (DOS 0x18aa59). */
#define g_main_window_flags (DAT_0018aa59)

/** Sprite list/manager passed to sprite_update_all. [inf] Was Ghidra DAT_0020fa10 (DOS 0x20fa10). */
#define g_sprite_list (DAT_0020fa10)

class Menu;

void *util_alloc_zeroed_b(size_t bytes, undefined4 file, undefined4 line);
void *util_alloc_zeroed(size_t bytes, undefined4 file, undefined4 line);
void util_free(Menu *data);
int *sprite_init(int *storage, int data, undefined4 flags);
int *sprite_destroy(int sprite, undefined4 flags);
void sprite_share_file(int sprite, int source);
void sprite_hide(int sprite);
void sprite_place(int sprite, int x, int y, undefined4 region);
void sprite_set_animation(int sprite, int animation);
void sprite_set_scale(int sprite, int scale);
void sprite_grab_picture(int sprite, ushort *bitmap, undefined4 *bounds);
void sprite_set_image(int sprite, ushort *bitmap);
void sprite_free_path(int sprite);
void sprite_update_all(void *table, int mode);
void screen_update_frame(void);
int newwins_run_window_events(undefined4 window, int mode);
undefined4 awaycurs_depth_scale_at(undefined4 mode, undefined4 x, undefined4 y, undefined4 *region, int *scale);
undefined4 *sound_load_sample(char *name, undefined4 mode, undefined4 flags);
void sound_play(uint *sample, uint volume);
bool sound_is_playing(int *sample);
void sound_free_sample(Menu *sample);

extern dword DAT_00160cb4[4][7];   /**< DOS 0x160cb4, a mask for each variant and phase. */
extern dword DAT_00102ac4;         /**< DOS 0x102ac4, sample volume. */
extern byte DAT_0018aa44;          /**< DOS 0x18aa44, current scene window. */
extern byte DAT_0018aa59;          /**< DOS 0x18aa59, scene redraw flags. */
extern byte DAT_0020fa10;          /**< DOS 0x20fa10, active sprite list. */

static const char sourceFile[] = "..\\bridge\\energize.cpp";

/** Per-target overlay, saved animation, and bitmap buffers for the dissolve. */
struct BeamSprite {
    Sprite *overlay;
    Sprite *target;
    unsigned bitmap_bytes;
    ushort *work_bitmap;
    ushort *original_bitmap;
    undefined4 bounds;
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

static short spriteShort(Sprite *sprite, SpriteField field)
{
    return *(short *)((byte *)sprite + field);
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
    newwins_run_window_events((undefined4)&g_main_window, 0);
    if (callback)
        callback();
    screen_update_frame();
}

static void drawEffect(BeamSprite &beam, int phase)
{
    memcpy(beam.work_bitmap, beam.original_bitmap, beam.bitmap_bytes);
    const int width = (short)beam.work_bitmap[0];
    const int height = (short)beam.work_bitmap[1];
    byte *pixels = (byte *)(beam.work_bitmap + 2);
    const unsigned pixelCount = beam.bitmap_bytes - 4;
    for (int y = 0; y < height; y += 4) {
        for (int x = 0; x < width; x += 4) {
            dword mask = g_energize_dissolve_masks[(rand() >> 3) & 3][phase];
            for (int row = 0; row < 4; ++row) {
                for (int col = 0; col < 4; ++col) {
                    unsigned offset = (y + row) * width + x + col;
                    if ((mask & (1UL << (row * 4 + col))) && offset < pixelCount)
                        pixels[offset] = 0x0d;
                }
            }
        }
    }
    sprite_set_image((int)beam.target, beam.work_bitmap);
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

/** Reads a signed sprite coordinate from the high half of an unaligned word. */
#define beamCoordinate(sprite, offset) (*(int *)((byte *)(sprite) + (offset) - 2) >> 16)

#define BEAM_STATUS(sprite) (*(byte *)((byte *)(sprite) + Status))
#define BEAM_FLAGS(sprite) (*(ushort *)((byte *)(sprite) + DrawFlags))
#define BEAM_FLAGS_LOW(sprite) (*(byte *)((byte *)(sprite) + DrawFlags))
#define DOS_BEAM_REFRESH() \
    newwins_run_window_events((undefined4)&g_main_window, 0); \
    if (callback) callback(); \
    screen_update_frame()
/** Marks a sprite for redraw: clears draw flags 0x23c, sets 0x1c and the visible bit. */
inline void beamPrepareDraw(Sprite *sprite)
{
    BEAM_FLAGS(sprite) &= 0xfdc3;
    BEAM_STATUS(sprite) |= 1;
    BEAM_FLAGS_LOW(sprite) |= 0x1c;
}
#define BEAM_VALUE(sprite, field) (*(int *)((byte *)(sprite) + (field)))
/** Play the DOS transporter overlay, dissolve, and audio for the selected sprites. */
void energize_run_sprite_effect(int *sprites, int count, char beamOut, code *callback, signed char effect)
{
    BeamSprite *beams = (BeamSprite *)util_alloc_zeroed_b(count * sizeof(BeamSprite), (undefined4)"..\\bridge\\energize.cpp", 0x3b);
    srand(count);
    Sprite *template_sprite = (Sprite *)util_alloc_zeroed(sizeof(Sprite), (undefined4)"..\\bridge\\energize.cpp", 0x40);
    if (template_sprite)
        template_sprite = (Sprite *)sprite_init((int *)template_sprite, (int)beam_overlay_names[(signed char)effect], 0);
    sprite_set_animation((int)template_sprite, 0);
    BEAM_STATUS(template_sprite) |= 4;
    sprite_hide((int)template_sprite);
    Sprite *overlay_template = template_sprite;
    BEAM_VALUE(template_sprite, Frame) = 0;
    // The two direction tables start one pointer apart and use the same stride.
    undefined4 *sample = sound_load_sample(beamOut == (char)1 ? beam_out_samples[(signed char)effect].sample : beam_in_samples[(signed char)effect].sample, 0, 0);

    BeamSprite *last = beams;
    BeamSprite *beam;
    int index = 0;
    if (count > 0) {
        beam = beams;
        do {
            Sprite *target = (Sprite *)*sprites++;
            beam->target = target;
            last = beam;
            ++index;
            BEAM_FLAGS_LOW(target) |= 0x10;
            ++beam;
        } while (index < count);
    }
    newwins_run_window_events((undefined4)&g_main_window, 5);
    if (!beamOut) {
        // The DOS loop repeatedly updates the final sprite prepared above.
        for (index = 0; index < count; index++) {
            Sprite *final_target = last->target;
            BEAM_STATUS(final_target) |= 1;
            BEAM_FLAGS(final_target) &= 0xfdc3;
            BEAM_FLAGS_LOW(final_target) |= 0x1c;
        }
    }
    sprite_update_all(&g_sprite_list, 5);

    for (index = 0, beam = beams; index < count; index++, beam++) {
        if (!(BEAM_VALUE(beam->target, Status) & 1)) {
            beam->target = 0;
            continue;
        }
        beam->animation = BEAM_VALUE(beam->target, Animation);
        BEAM_STATUS(beam->target) |= 4;
        sprite_free_path((int)beam->target);
        // The original does not check the allocations here.
        Sprite *overlay = (Sprite *)util_alloc_zeroed(sizeof(Sprite), (undefined4)"..\\bridge\\energize.cpp", 100);
        if (overlay)
            overlay = (Sprite *)sprite_init((int *)overlay, 0, 1);
        beam->overlay = overlay;
        sprite_share_file((int)overlay, (int)overlay_template);
        sprite_place((int)beam->overlay, beamCoordinate(beam->target, ScreenX), beamCoordinate(beam->target, ScreenY), 0);
        BEAM_VALUE(beam->overlay, DrawOrder) = BEAM_VALUE(beam->target, DrawOrder) - 1;
        g_main_window_flags |= 0x40;
        Sprite *target = beam->target;
        int scale;
        if (beamCoordinate(target, Width) > beamCoordinate(target, Height)) {
            awaycurs_depth_scale_at(2, beamCoordinate(target, ScreenX), beamCoordinate(target, ScreenY), 0, &scale);
            sprite_set_scale((int)beam->overlay, scale);
        } else {
            sprite_set_scale((int)beam->overlay, BEAM_VALUE(target, Scale));
        }
        beam->width = beamCoordinate(beam->target, Width);
        beam->height = beamCoordinate(beam->target, Height);
        beam->bitmap_bytes = beam->width * beam->height + 4;
        beam->original_bitmap = (ushort *)util_alloc_zeroed_b(beam->bitmap_bytes + 0x20, (undefined4)"..\\bridge\\energize.cpp", 0x7b);
        beam->work_bitmap = (ushort *)util_alloc_zeroed_b(beam->bitmap_bytes + 0x20, (undefined4)"..\\bridge\\energize.cpp", 0x7c);
        sprite_grab_picture((int)beam->target, beam->original_bitmap, &beam->bounds);
        if (!beamOut)
            sprite_hide((int)beam->target);
    }
    if (sample)
        sound_play((uint *)sample, g_sound_volume);

    for (;;) {
        for (index = 0, beam = beams; index < count; index++, beam++) {
            if (beam->target && !(BEAM_VALUE(beam->overlay, Status) & 4))
                break;
        }
        if (index != count) {
            DOS_BEAM_REFRESH();
            continue;
        }
        break;
    }

    for (index = 0, beam = beams; index < count; index++, beam++) {
        if (beam->target) {
            sprite_set_animation((int)beam->overlay, 1);
            BEAM_STATUS(beam->overlay) &= 0xdb;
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
        phase = 6;
        phase_step = -1;
    }
    for (int phase_count = 0; phase_count < 7; phase_count++, phase += phase_step) {
        dword deadline = diff_game_clock() + 60;
        int mask_phase = phase;
        do {
            for (index = 0, beam = beams; index < count; index++, beam++) {
                if (beam->target) {
                    memcpy(beam->work_bitmap, beam->original_bitmap, beam->bitmap_bytes);
                    // The bitmap starts with two 16-bit dimensions followed by its pixels.
                    short *dimensions = (short *)beam->work_bitmap;
                    byte *pixels = (byte *)(dimensions + 2);
                    byte *end = (byte *)dimensions + beam->bitmap_bytes;
                    for (int y = 0; y < (*(int *)dimensions >> 16); y += 4) {
                        for (int x = 0; x < dimensions[0]; x += 4) {
                            dword mask = g_energize_dissolve_masks[(rand() >> 3) & 3][phase];
                            for (int b = 0, row = y; b != 16; b += 4, row++) {
                                for (int bit = b, col = x; col != x + 4; col++, bit++) {
                                    if (mask & (1UL << bit)) {
                                        byte *pixel = pixels + row * dimensions[0] + col;
                                        if (pixel < end)
                                            *pixel = 0x0d;
                                    }
                                }
                            }
                        }
                    }
                    sprite_set_image((int)beam->target, beam->work_bitmap);
                }
            }
            DOS_BEAM_REFRESH();
        } while ((long)(diff_game_clock() - deadline) < 0);
    }
    while (sample && sound_is_playing((int *)sample)) {
        DOS_BEAM_REFRESH();
    }

    for (index = 0, beam = beams; index < count; index++, beam++) {
        if (beam->target) {
            sprite_set_image((int)beam->target, 0);
            BEAM_STATUS(beam->target) |= 1;
            BEAM_FLAGS(beam->target) &= 0xfdc3;
            BEAM_FLAGS_LOW(beam->target) |= 0x1c;
            sprite_set_animation((int)beam->target, beam->animation);
            BEAM_STATUS(beam->target) &= 0xdb;
            if (beam->overlay)
                util_free((Menu *)sprite_destroy((int)beam->overlay, 0));
            util_free((Menu *)beam->original_bitmap);
            util_free((Menu *)beam->work_bitmap);
        }
    }
    util_free((Menu *)beams);
    if (overlay_template)
        util_free((Menu *)sprite_destroy((int)overlay_template, 0));
    if (sample)
        sound_free_sample((Menu *)sample);
}

#undef BEAM_STATUS
#undef BEAM_FLAGS
#undef BEAM_FLAGS_LOW
#undef DOS_BEAM_REFRESH
#undef BEAM_VALUE
#else
void energize_run_sprite_effect(int *sprites, int count, char beamOut, code *callback, signed char effect)
{
    static char *const overlayNames[] = {"teffect.spr", "chodbeam.spr"};
    static char *const sampleNames[][2] = {
        {"beamin.rac", "beamout.rac"}, {"acid.rac", "acid.rac"}
    };
    if (count < 0 || effect >= sizeof(overlayNames) / sizeof(*overlayNames))
        return;

    BeamSprite *beams = (BeamSprite *)util_alloc_zeroed_b(count * sizeof(*beams), (undefined4)sourceFile, 0x3b);
    if (count && !beams)
        return;
    srand(count);
    int *storage = (int *)util_alloc_zeroed(sizeof(Sprite), (undefined4)sourceFile, 0x40);
    if (!storage) {
        util_free((Menu *)beams);
        return;
    }
    Sprite *overlay_template = (Sprite *)sprite_init(storage, (int)overlayNames[effect], 0);
    sprite_set_animation((int)overlay_template, 0);
    spriteStatus(overlay_template) |= 4;
    sprite_hide((int)overlay_template);
    spriteInt(overlay_template, Frame) = 0;
    undefined4 *sample = sound_load_sample(sampleNames[effect][beamOut == 1], 0, 0);

    int i;
    for (i = 0; i < count; ++i) {
        beams[i].target = (Sprite *)sprites[i];
        spriteInt(beams[i].target, DrawFlags) |= 0x10;
    }
    newwins_run_window_events((undefined4)&g_main_window, 5);
    if (!beamOut && count) {
        // Both binaries repeatedly update the final entry from the loop above.
        Sprite *last = beams[count - 1].target;
        prepareDraw(last);
    }
    sprite_update_all(&g_sprite_list, 5);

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
        sprite_free_path((int)target);

        storage = (int *)util_alloc_zeroed(sizeof(Sprite), (undefined4)sourceFile, 100);
        if (!storage) {
            spriteStatus(target) = status;
            beam.target = 0;
            continue;
        }
        beam.overlay = (Sprite *)sprite_init(storage, 0, 1);
        sprite_share_file((int)beam.overlay, (int)overlay_template);
        sprite_place((int)beam.overlay, spriteShort(target, ScreenX), spriteShort(target, ScreenY), 0);
        spriteInt(beam.overlay, DrawOrder) = spriteInt(target, DrawOrder) - 1;
#if defined(PLATFORM_MAC)
        spriteInt((Sprite *)&g_main_window, DrawFlags) |= 0x4000;
#else
        g_main_window_flags |= 0x40;
#endif
        if (spriteShort(target, Height) < spriteShort(target, Width)) {
            int scale;
            awaycurs_depth_scale_at(2, spriteShort(target, ScreenX), spriteShort(target, ScreenY), 0, &scale);
            sprite_set_scale((int)beam.overlay, scale);
        } else {
            sprite_set_scale((int)beam.overlay, spriteInt(target, Scale));
        }
        beam.width = spriteShort(target, Width);
        beam.height = spriteShort(target, Height);
        beam.bitmap_bytes = beam.width * beam.height + 4;
        beam.original_bitmap = (ushort *)util_alloc_zeroed_b(beam.bitmap_bytes + 0x20, (undefined4)sourceFile, 0x7b);
        beam.work_bitmap = (ushort *)util_alloc_zeroed_b(beam.bitmap_bytes + 0x20, (undefined4)sourceFile, 0x7c);
        if (!beam.original_bitmap || !beam.work_bitmap) {
            util_free((Menu *)sprite_destroy((int)beam.overlay, 0));
            util_free((Menu *)beam.original_bitmap);
            util_free((Menu *)beam.work_bitmap);
            spriteStatus(target) = status;
            beam.target = 0;
            continue;
        }
        sprite_grab_picture((int)target, beam.original_bitmap, &beam.bounds);
        if (!beamOut)
            sprite_hide((int)target);
    }
    if (sample)
        sound_play((uint *)sample, g_sound_volume);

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
            sprite_set_animation((int)beam.overlay, 1);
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
        } while ((long)(diff_game_clock() - deadline) < 0);
    }
    while (sample && sound_is_playing((int *)sample))
        pumpEffect(callback);

    for (i = 0; i < count; ++i) {
        BeamSprite &beam = beams[i];
        if (beam.target) {
            sprite_set_image((int)beam.target, 0);
            prepareDraw(beam.target);
            sprite_set_animation((int)beam.target, beam.animation);
            spriteStatus(beam.target) &= ~0x24;
            util_free((Menu *)sprite_destroy((int)beam.overlay, 0));
            util_free((Menu *)beam.original_bitmap);
            util_free((Menu *)beam.work_bitmap);
        }
    }
    util_free((Menu *)beams);
    util_free((Menu *)sprite_destroy((int)overlay_template, 0));
    if (sample)
        sound_free_sample((Menu *)sample);
}
#endif
