#include <genesis.h>
#include "scenes/scene.h"
#include "input.h"
#include "game.h"
#include "resources.h"

int main(bool hard_reset)
{
    (void)hard_reset;

    JOY_init();

    audio_init();

    scene_init(SCENE_SPLASH);

    while (TRUE)
    {
        input_update();

        scene_update();

        scene_draw();

        SYS_doVBlankProcess();
    }

    return 0;
}
