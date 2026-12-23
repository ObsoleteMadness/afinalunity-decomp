/** @file phasanim.h
 *  @brief Functions of movement/phasanim.cpp, phasanim. */
#ifndef TREK_PHASANIM_H
#define TREK_PHASANIM_H
#include "types.h"

class NewwinsWindow;
struct PhaserBeam;
class ScreenPoint;

NewwinsWindow *phasanim_open_beam_window(ScreenPoint *from,ScreenPoint *to);
void phasanim_static_init(void);
PhaserBeam *phasanim_beam_ctor(PhaserBeam *self);

#endif
