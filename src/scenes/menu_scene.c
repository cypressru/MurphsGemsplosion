#include <genesis.h>
#include "game_scene.h"
#include "menu_scene.h"
#include "scene.h"
#include "../input.h"
#include "../game.h"
#include "resources.h"

static u8 selected_option;
#define MENU_1P 0
#define MENU_2P 1
#define MENU_OPTIONS_COUNT 2

void menu_scene_init(void)
{
    VDP_clearPlane(BG_A, TRUE);

    // Same tile index as the title and game backgrounds
    u16 background_tile_index = TILE_USER_INDEX + 100;
    VDP_drawImageEx(BG_B, &background_img,
                    TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, background_tile_index), 0, 0, FALSE,
                    TRUE);
    PAL_setPalette(PAL3, background_img.palette->data, DMA);

    PAL_setColor(0, RGB24_TO_VDPCOLOR(0x000000));
    PAL_setColor(15, RGB24_TO_VDPCOLOR(0xFFFFFF)); // font

    SPR_init();
    murph_init();

    VDP_drawText("1 PLAYER", 16, 10);
    VDP_drawText("2 PLAYERS", 16, 12);

    selected_option = MENU_1P;
}

void menu_scene_deinit(void)
{
    murph_cleanup();
    VDP_clearPlane(BG_A, TRUE);
}

void menu_scene_update(void)
{
    murph_update();

    if (input_pressed(BUTTON_UP))
    {
        if (selected_option > 0)
            selected_option--;
    }
    if (input_pressed(BUTTON_DOWN))
    {
        if (selected_option < MENU_OPTIONS_COUNT - 1)
            selected_option++;
    }

    if (input_pressed(BUTTON_START) || input_pressed(BUTTON_A))
    {
        GameMode mode = (selected_option == MENU_1P) ? MODE_1P : MODE_2P;
        game_scene_start(mode);
    }

    if (input_pressed(BUTTON_B))
    {
        scene_change(SCENE_TITLE);
    }
}

void menu_scene_draw(void)
{
    VDP_drawText("  ", 14, 10);
    VDP_drawText("  ", 14, 12);

    if (selected_option == MENU_1P)
        VDP_drawText(">", 14, 10);
    else
        VDP_drawText(">", 14, 12);

    SPR_update();
}
