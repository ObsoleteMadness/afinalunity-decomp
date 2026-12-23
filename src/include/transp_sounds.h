/** @file transp_sounds.h
 *  @brief The sounds of the transporter room, loaded by transporter_room_loop. */
#ifndef TRANSP_SOUNDS_H
#define TRANSP_SOUNDS_H

struct AudioSample;
struct TranspSoundEntry {
  char *filename;        /**< +0x00 .rac/.voc filename */
  signed char flag;      /**< +0x04 load flag passed to sound_load_sample */
  byte pad[3];
  AudioSample *handle;     /**< +0x08 the loaded sample */
};
enum { TRANSP_SOUND_COUNT = 4 };
extern TranspSoundEntry g_transp_sounds[TRANSP_SOUND_COUNT];  /**< DOS 0x1612e4 */
#define g_transporter_loop_sound   g_transp_sounds[0].handle
#define g_transporter_open_sfx     g_transp_sounds[1].handle   /* DOS 0x1612f8 */
#define g_transporter_close_sfx    g_transp_sounds[2].handle   /* DOS 0x161304 */
#define g_transporter_slider_sound g_transp_sounds[3].handle   /* DOS 0x161310 */

#endif
