#ifndef GEMSPLOSION_INPUT_H
#define GEMSPLOSION_INPUT_H

#include <genesis.h>

// Menu input, pad 1 only. Gameplay reads both pads itself.
void input_update(void);

bool input_pressed(u16 button);

#endif // GEMSPLOSION_INPUT_H
