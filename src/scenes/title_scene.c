#include <genesis.h>
#include "title_scene.h"
#include "scene.h"
#include "../input.h"
#include "../game.h"
#include "resources.h"

typedef enum
{
    INTRO_WAIT,
    INTRO_CONTROLLED,
    INTRO_DETONATION,
    INTRO_PRESS_START
} IntroState;

static IntroState intro_state;
static u16 intro_timer;
static u16 blink_timer;
static bool show_text;

static u16 background_tile_index;
static u16 controlled_tile_index;
static u16 detonation_tile_index;
static u16 press_start_tile_index;

void title_scene_init(void)
{
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    PAL_setColor(0, RGB24_TO_VDPCOLOR(0x000000));

    // Same tile index as the menu and game backgrounds
    background_tile_index = TILE_USER_INDEX + 100;
    VDP_drawImageEx(BG_B, &title_img,
                    TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, background_tile_index), 0, 0, FALSE,
                    TRUE);
    PAL_setPalette(PAL3, title_img.palette->data, DMA);

    // The words and prompt load one at a time during the intro
    controlled_tile_index = background_tile_index + title_img.tileset->numTile;
    detonation_tile_index = controlled_tile_index + controlled_img.tileset->numTile;
    press_start_tile_index = detonation_tile_index + detonation_img.tileset->numTile;

    intro_state = INTRO_WAIT;
    intro_timer = 0;
    blink_timer = 0;
    show_text = TRUE;
}

void title_scene_deinit(void)
{
    // BG_B stays so the menu draws over the same background
    VDP_clearPlane(BG_A, TRUE);
}

void title_scene_update(void)
{
    switch (intro_state)
    {
    case INTRO_WAIT:
        intro_timer++;
        if (intro_timer >= 30)
        {
            // Each word gets its own palette line; PAL2 is blinked for the prompt
            VDP_drawImageEx(BG_A, &controlled_img,
                            TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, controlled_tile_index), 4, 14,
                            FALSE, TRUE);
            PAL_setPalette(PAL0, controlled_img.palette->data, DMA);
            play_explosion_sfx();
            intro_state = INTRO_CONTROLLED;
            intro_timer = 0;
        }
        break;

    case INTRO_CONTROLLED:
        intro_timer++;
        if (intro_timer >= 30)
        {
            VDP_drawImageEx(BG_A, &detonation_img,
                            TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, detonation_tile_index), 16, 18,
                            FALSE, TRUE);
            PAL_setPalette(PAL1, detonation_img.palette->data, DMA);
            play_explosion_sfx();
            intro_state = INTRO_DETONATION;
            intro_timer = 0;
        }
        break;

    case INTRO_DETONATION:
        intro_timer++;
        if (intro_timer >= 30)
        {
            // Already playing when coming back from the menu
            if (!XGM_isPlaying())
                XGM_startPlay(bgm_music);

            VDP_drawImageEx(BG_A, &press_start_img,
                            TILE_ATTR_FULL(PAL2, TRUE, FALSE, FALSE, press_start_tile_index), 12,
                            22, FALSE, TRUE);
            PAL_setPalette(PAL2, press_start_img.palette->data, DMA);
            intro_state = INTRO_PRESS_START;
            intro_timer = 0;
            blink_timer = 0;
            show_text = TRUE;
        }
        break;

    case INTRO_PRESS_START:
        blink_timer++;
        if (blink_timer >= 30)
        {
            blink_timer = 0;
            show_text = !show_text;
        }

        if (input_pressed(BUTTON_START))
        {
            scene_change(SCENE_MENU);
        }
        break;
    }
}

void title_scene_draw(void)
{
    if (intro_state != INTRO_PRESS_START)
        return;

    // Blink by swapping PAL2 between the image colors and black
    if (show_text)
    {
        PAL_setPalette(PAL2, press_start_img.palette->data, DMA);
    }
    else
    {
        u16 hidden_palette[16];
        for (u8 i = 0; i < 16; i++)
            hidden_palette[i] = RGB24_TO_VDPCOLOR(0x000000);
        PAL_setPalette(PAL2, hidden_palette, DMA);
    }
}
