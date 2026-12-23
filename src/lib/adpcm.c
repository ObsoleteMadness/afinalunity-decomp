/** @file adpcm.c
 *  @brief Decodes the game's sound samples: IMA ADPCM, 4 bits a sample, the low nibble first.
 *
 *  The original's code is the output of another C compiler (most likely GCC 2), assembled into the program; the Mac version has the same
 *  functions as compiled C (Mac 0x18281c, 0x182b24).  Watcom compiles C to other instructions, so the MS-DOS build has them as inline
 *  assembly; the other platforms use the C next to it.
 *  @cflags -5s -s */
#include "adpcm.h"

/** Change of the step index for each 4-bit code. */
const signed char adpcm_index_change[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
/** The quantiser's step sizes. */
const short adpcm_step_sizes[] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173,
    190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
    2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818,
    18500, 20350, 22385, 24623, 27086, 29794, 32767};

#if defined(PLATFORM_DOS)

#include "../platform/dos/adpcm_asm.h"

#else

enum { LAST_STEP = sizeof adpcm_step_sizes / sizeof adpcm_step_sizes[0] - 1, SIGN_BIT = 8, SAMPLE_LOW = -0x8000, SAMPLE_HIGH = 0x7fff };

/** Decodes one 4-bit code and writes the sample; returns the place behind it. */
static unsigned char *decode_code(struct SampleDecoderState *state, int code, unsigned char *to)
{
    int change = (2 * (code & 7) + 1) * state->step >> 3, index = state->step_index + adpcm_index_change[code];
    int sample = state->predictor + (code & SIGN_BIT ? -change : change);
    state->predictor = sample < SAMPLE_LOW ? SAMPLE_LOW : sample > SAMPLE_HIGH ? SAMPLE_HIGH : sample;
    state->step_index = index < 0 ? 0 : index > LAST_STEP ? LAST_STEP : index;
    state->step = adpcm_step_sizes[state->step_index];
    if (state->sample_bits == 16) {
        *(short *)to = (short)state->predictor;
        return to + 2;
    }
    *to = (unsigned char)((state->predictor - SAMPLE_LOW) >> 8);
    return to + 1;
}

/** Decodes the next code of a channel, which takes a new byte for every second one. */
static unsigned char *decode_channel(struct SampleDecoderState *state, const unsigned char **from, unsigned char *to)
{
    state->on_low_nibble ^= 1;
    if (state->on_low_nibble) state->held_byte = *(*from)++;
    return decode_code(state, (state->on_low_nibble ? state->held_byte : state->held_byte >> 4) & 15, to);
}

#endif

/** @brief Decodes one channel.  @param bytes size of the decoded data, counted as 16-bit samples */
void adpcm_decode_mono(void *from, void *to, int bytes, void *state)
{
#if defined(PLATFORM_DOS)
    adpcm_decode_mono_1(); adpcm_decode_mono_2(); adpcm_decode_mono_3(); adpcm_decode_mono_4(); adpcm_decode_mono_5();
    adpcm_decode_mono_6(); adpcm_decode_mono_7(); adpcm_decode_mono_8();
#else
    const unsigned char *in = (const unsigned char *)from;
    unsigned char *out = (unsigned char *)to;
    int samples;
    for (samples = bytes / 2; samples > 0; samples -= 2, in++) {
        out = decode_code((struct SampleDecoderState *)state, *in & 15, out);
        out = decode_code((struct SampleDecoderState *)state, *in >> 4, out);
    }
#endif
}

/** @brief Decodes two channels, which take turns with whole bytes of two samples each.  @param state two of them, left and right */
void adpcm_decode_stereo(void *from, void *to, int bytes, void *state)
{
#if defined(PLATFORM_DOS)
    adpcm_decode_stereo_1(); adpcm_decode_stereo_2(); adpcm_decode_stereo_3(); adpcm_decode_stereo_4(); adpcm_decode_stereo_5();
    adpcm_decode_stereo_6(); adpcm_decode_stereo_7(); adpcm_decode_stereo_8(); adpcm_decode_stereo_9();
#else
    const unsigned char *in = (const unsigned char *)from;
    unsigned char *out = (unsigned char *)to;
    struct SampleDecoderState *channels = (struct SampleDecoderState *)state;
    int frames;
    for (frames = bytes / 4; frames > 0; frames--) {
        out = decode_channel(&channels[0], &in, out);
        out = decode_channel(&channels[1], &in, out);
    }
#endif
}
