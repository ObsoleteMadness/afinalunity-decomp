#ifndef TREK_ENERGIZE_H
#define TREK_ENERGIZE_H

class Sprite;

#include "types.h"

/* The sprite addresses use the existing 32-bit game interface. */
/** Run the transporter effect on each sprite and invoke the callback during refreshes. */
void energize_run_sprite_effect(Sprite **sprites, int count, char beamOut, void (*callback)(void), signed char effect);

#endif
