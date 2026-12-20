#ifndef TREK_AUDIO_CHANNEL_H
#define TREK_AUDIO_CHANNEL_H

struct AudioListNode;

/** Active sample and queued cues for one combat audio channel. */
struct AudioChannel {
  void *sample;
  int state;
  int start_time;
  int speaker_id;
  AudioListNode *queue;
};

#endif
