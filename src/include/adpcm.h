/** @file adpcm.h
 *  @brief The decoder of the 4-bit sound samples (lib/adpcm.c). */
#ifndef ADPCM_H
#define ADPCM_H

/** State of the decoder for one channel. */
struct SampleDecoderState {
    int   predictor;            /**< the last sample */
    int   held_byte;            /**< stereo: the byte whose high nibble comes next */
    short step;                 /**< +0x08 the quantiser step; 7 at the start */
    short step_index;           /**< +0x0a */
    short sample_bits;          /**< +0x0c 8 or 16 */
    short on_low_nibble;        /**< stereo: 1 after the low nibble */
};

#ifdef __cplusplus
extern "C" {
#endif
void adpcm_decode_mono(void *from, void *to, int bytes, void *state);
void adpcm_decode_stereo(void *from, void *to, int bytes, void *state);
#ifdef __cplusplus
}
#endif

#endif
