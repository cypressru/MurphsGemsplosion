#include "input.h"

static u16 current_state = 0;
static u16 previous_state = 0;

void input_update(void)
{
    previous_state = current_state;
    current_state = JOY_readJoypad(JOY_1);
}

bool input_pressed(u16 button)
{
    return (current_state & button) && !(previous_state & button);
}
