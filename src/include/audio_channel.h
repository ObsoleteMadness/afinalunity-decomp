#ifndef TREK_AUDIO_CHANNEL_H
#define TREK_AUDIO_CHANNEL_H

struct ListNode;
struct AudioSample;

/** AudioChannel::state.  4 and 5 are tested like 1 and 2, but nothing sets them. */
enum ChannelState {
  CHANNEL_FREE = -1, CHANNEL_SAMPLE = 1, CHANNEL_STREAM = 2, CHANNEL_SAMPLE_B = 4, CHANNEL_STREAM_B = 5
};

/** Active sample and queued cues for one combat audio channel. */
struct AudioChannel {
  AudioSample *sample;
  int state;                       /**< ChannelState */
  int start_time;
  int speaker_id;
  ListNode *queue;
};

#endif
