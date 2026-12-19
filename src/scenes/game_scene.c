#include <genesis.h>
#include "game_scene.h"
#include "scene.h"
#include "../input.h"
#include "../game.h"
#include "resources.h"

static GameMode next_mode = MODE_1P;

void game_scene_start(GameMode mode)
{
    next_mode = mode;
    scene_change(SCENE_GAME);
}

void game_scene_init(void)
{
    game_init(next_mode);

    PAL_setColor(0, RGB24_TO_VDPCOLOR(0x000000));
    game_draw_borders();
    murph_init();
    // Murph uses PAL2 0-5, the explosion sprite uses 6-15
    PAL_setColors(PAL2 * 16 + 6, explosion_pal.data + 6, 10, DMA);
}

void game_scene_deinit(void)
{
    game_cleanup();
    VDP_clearPlane(BG_A, TRUE);
}

void game_scene_update(void)
{
    game_update();

    if (game.game_over && input_pressed(BUTTON_START))
        scene_change(SCENE_MENU);
}

void game_scene_draw(void)
{
    game_draw();
}
