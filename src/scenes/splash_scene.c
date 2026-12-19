#include <genesis.h>
#include "splash_scene.h"
#include "scene.h"
#include "resources.h"

#define SPLASH_DURATION 180 // frames

// 256x256 logo on a 320x224 screen: centered, top 32px cut off so the text shows
#define LOGO_X 4
#define LOGO_Y -4

static u16 splash_timer;
static u16 logo_tile_index;

void splash_scene_init(void)
{
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    u16 black_palette[16];
    for (u8 i = 0; i < 16; i++)
        black_palette[i] = RGB24_TO_VDPCOLOR(0x000000);
    PAL_setPalette(PAL1, black_palette, DMA);
    PAL_setPalette(PAL2, black_palette, DMA);
    PAL_setPalette(PAL3, black_palette, DMA);

    PAL_setColor(0, RGB24_TO_VDPCOLOR(0x000000));

    splash_timer = 0;

    logo_tile_index = TILE_USER_INDEX;
    VDP_drawImageEx(BG_A, &psyops_logo_img,
                    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, logo_tile_index), LOGO_X, LOGO_Y,
                    FALSE, TRUE);
    PAL_setPalette(PAL0, psyops_logo_img.palette->data, DMA);
}

void splash_scene_deinit(void)
{
    VDP_clearPlane(BG_A, TRUE);
}

void splash_scene_update(void)
{
    splash_timer++;

    if (splash_timer >= SPLASH_DURATION)
    {
        scene_change(SCENE_TITLE);
    }
}

void splash_scene_draw(void)
{
}
