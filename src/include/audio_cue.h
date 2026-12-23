/** @file audio_cue.h
 *  @brief The recordings that combat and engineering play by number (cues.h names the numbers). */
#ifndef AUDIO_CUE_H
#define AUDIO_CUE_H

struct AudioCueDef {
  int speaker_id;
  char *filename;
  AudioSample *preloaded_sample;    /**< +0x08 0: the file is streamed */
  int cooldown_until;             /**< +0x0c quiet until this game clock */
  int cooldown;                   /**< +0x10 clock units before the cue may play again */
};
extern AudioCueDef g_unit_cues[0x84];     /**< DOS 0x164c4c */

#endif
