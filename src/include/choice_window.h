#ifndef TREK_CHOICE_WINDOW_H
#define TREK_CHOICE_WINDOW_H

#include "sprite.h"

/** The choice list window. */
class ChoiceWindow {
public:
    ~ChoiceWindow();                                     /**< DOS 0x1fd66 */
    void operator delete(void *p) { util_free(p); }
    ChoiceWindow(int x, int y, char **lines, int count); /**< DOS 0x1f472 */
    void *operator new(unsigned size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    byte unknown_00[0xa4];
};

/** Prompt with labeled buttons (0x14c bytes). */
class QuestionWindow {
public:
    QuestionWindow(int x, int y, char *question, char **answers, int speaker, int voice);  /**< DOS 0x1ffb2 */
    ~QuestionWindow();                                                                  /**< DOS 0x20655 */
    short run(int mode);                                                                /**< DOS 0x1be4d */
    byte data[0x14c];
    void *operator new(unsigned size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    void operator delete(void *p) { util_free(p); }
};

#endif
