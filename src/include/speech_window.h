#ifndef TREK_SPEECH_WINDOW_H
#define TREK_SPEECH_WINDOW_H

#include "platform.h"

/** The framed text and portrait of someone speaking, as its users see it; newwins.h lays it out as TalkWindow. */
class SpeechWindow {
public:
    ~SpeechWindow();                                     /**< DOS 0x1ebda */
    void operator delete(void *p) { util_free(p); }
    SpeechWindow(int x, int y, char *text, int speaker, void *voice, int talk_animation, int idle_animation);   /**< DOS 0x1e3d0 */
    void *operator new(unsigned size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    byte reserved_00[0x158];
};

#endif
