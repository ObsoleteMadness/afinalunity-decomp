#ifndef TREK_AUDIO_CHANNEL_H
#define TREK_AUDIO_CHANNEL_H

struct ListNode;
struct DosSample;

/** Active sample and queued cues for one combat audio channel. */
struct AudioChannel {
  DosSample *sample;
  int state;
  int start_time;
  int speaker_id;
  ListNode *queue;
};

#endif
