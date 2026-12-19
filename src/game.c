#include <genesis.h>
#include "game.h"
#include "resources.h"

GameData game;

static u16 gems_base_tile_index;
static u16 border_base_tile_index;

// What is currently on BG_A for each grid cell
static u8 drawn_cells[2][GRID_WIDTH][GRID_HEIGHT];

// Sparkles that twinkle on random gems
#define MAX_SPARKLES 8

typedef struct
{
    Sprite *sprite;
    s16 x, y;
    u8 timer;
    u8 active;
} Sparkle;

static Sparkle sparkles[MAX_SPARKLES];
static u16 sparkle_timer;

// Pop animation, one sprite per cleared gem
#define MAX_EXPLOSIONS 32
#define EXPLOSION_DURATION 30 // 6 frames * 5 ticks (see resources.res)

typedef struct
{
    Sprite *sprite;
    s16 x, y;
    u8 timer;
    u8 active;
    u8 player_index;
} Explosion;

static Explosion explosions[MAX_EXPLOSIONS];

// Background shake on each pop
static u8 shake_timer;
static u8 shake_phase;

// Murph, standing between the grids
static Sprite *murph_sprite_instance;
static u8 murph_anim_state; // MURPH_ANIM_*
static u8 murph_anim_timer;
static u8 murph_blink_timer; // time until next blink, or time spent dizzy
static u8 murph_anim_frame;

#define MURPH_X 136 // (320 - 48) / 2
#define MURPH_Y 102 // standing on the sidewalk

// Rows of murph_sheet.png
#define MURPH_ANIM_IDLE 0
#define MURPH_ANIM_BLINK 1
#define MURPH_ANIM_DIZZY 2

#define MURPH_BLINK_FRAMES 7
#define MURPH_DIZZY_FRAMES 7
#define MURPH_FRAME_SPEED 4 // ticks per frame
#define MURPH_BLINK_INTERVAL 90
#define MURPH_DIZZY_DURATION 30

static void player_init(PlayerData *p, u8 player_number);
static void player_update(PlayerData *p);
static void player_draw(PlayerData *p);
static void spawn_pair(PlayerData *p);
static bool check_collision(PlayerData *p, s16 x, s16 y, u8 rotation);
static void try_rotate(PlayerData *p, u8 rotation);
static void place_pair(PlayerData *p);
static bool do_gravity(PlayerData *p);
static u16 check_matches(PlayerData *p);
static void remove_matches(PlayerData *p);
static s16 get_gem2_x(s16 x, u8 rotation);
static s16 get_gem2_y(s16 y, u8 rotation);
static u8 random_gem(void);
static void explosion_spawn_for_player(PlayerData *p, u8 player_index);
static bool explosion_update_for_player(u8 player_index);
static void shake_start(void);
static void draw_grid_border(s16 grid_x, s16 grid_y);
static void release_effect_sprites(void);
static void murph_trigger_reaction(void);

static u8 random_gem(void)
{
    return (random() % GEM_COUNT) + 1;
}

// Nine-slice border around a grid. grid_x/grid_y in pixels.
static void draw_grid_border(s16 grid_x, s16 grid_y)
{
    s16 tile_x = grid_x / 8;
    s16 tile_y = grid_y / 8;

    // 6x12 gems of 16px = 12x24 tiles
    const u8 grid_tile_width = 12;
    const u8 grid_tile_height = 24;

    // border_tiles.png is a 3x3 sheet; the middle tile is left out so the background shows
    const u16 TILE_TL = border_base_tile_index + 0;
    const u16 TILE_TM = border_base_tile_index + 1;
    const u16 TILE_TR = border_base_tile_index + 2;
    const u16 TILE_ML = border_base_tile_index + 3;
    const u16 TILE_MR = border_base_tile_index + 5;
    const u16 TILE_BL = border_base_tile_index + 6;
    const u16 TILE_BM = border_base_tile_index + 7;
    const u16 TILE_BR = border_base_tile_index + 8;

    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_TL), tile_x - 1,
                     tile_y - 1);

    for (u8 i = 0; i < grid_tile_width; i++)
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_TM), tile_x + i,
                         tile_y - 1);

    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_TR),
                     tile_x + grid_tile_width, tile_y - 1);

    for (u8 i = 0; i < grid_tile_height; i++)
    {
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_ML), tile_x - 1,
                         tile_y + i);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_MR),
                         tile_x + grid_tile_width, tile_y + i);
    }

    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_BL), tile_x - 1,
                     tile_y + grid_tile_height);

    for (u8 i = 0; i < grid_tile_width; i++)
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_BM), tile_x + i,
                         tile_y + grid_tile_height);

    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_BR),
                     tile_x + grid_tile_width, tile_y + grid_tile_height);
}

// XGM reserves PCM ids below 64 for music
#define SFX_ID_MOVE 64
#define SFX_ID_GAMEOVER 65
#define SFX_ID_EXPLOSION 66

static void play_move_sfx(void)
{
    XGM_startPlayPCM(SFX_ID_MOVE, 8, SOUND_PCM_CH2);
}

static void play_gameover_sfx(void)
{
    XGM_startPlayPCM(SFX_ID_GAMEOVER, 15, SOUND_PCM_CH2);
}

void play_explosion_sfx(void)
{
    XGM_startPlayPCM(SFX_ID_EXPLOSION, 12, SOUND_PCM_CH2);
}

// Called once from main() before anything plays a sound
void audio_init(void)
{
    XGM_setPCM(SFX_ID_MOVE, sfx_move, sizeof(sfx_move));
    XGM_setPCM(SFX_ID_GAMEOVER, sfx_gameover, sizeof(sfx_gameover));
    XGM_setPCM(SFX_ID_EXPLOSION, sfx_explosion, sizeof(sfx_explosion));
}

// Partner gem position for a given rotation
static s16 get_gem2_x(s16 x, u8 rotation)
{
    switch (rotation)
    {
    case ROT_LEFT:
        return x - 1;
    case ROT_RIGHT:
        return x + 1;
    default:
        return x;
    }
}

static s16 get_gem2_y(s16 y, u8 rotation)
{
    switch (rotation)
    {
    case ROT_UP:
        return y - 1;
    case ROT_DOWN:
        return y + 1;
    default:
        return y;
    }
}

void game_init(GameMode mode)
{
    memset(&game, 0, sizeof(GameData));

    game.num_players = (mode == MODE_2P) ? 2 : 1;
    game.game_over = FALSE;

    // Seeded from how long the player sat in the menus
    setRandomSeed(getTick());

    gems_base_tile_index = TILE_USER_INDEX;
    VDP_loadTileSet(&gems_tileset, gems_base_tile_index, DMA);

    border_base_tile_index = gems_base_tile_index + gems_tileset.numTile;
    VDP_loadTileSet(&border_tileset, border_base_tile_index, DMA);

    PAL_setPalette(PAL1, gems_pal.data, DMA);
    PAL_setPalette(PAL0, border_pal.data, DMA);

    // PAL0 15 is white for the font and the sparkles
    PAL_setColor(15, RGB24_TO_VDPCOLOR(0xFFFFFF));

    VDP_drawImageEx(BG_B, &background_img,
                    TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, TILE_USER_INDEX + 100), 0, 0, FALSE,
                    TRUE);
    PAL_setPalette(PAL3, background_img.palette->data, DMA);

    SPR_init();

    for (u8 i = 0; i < MAX_SPARKLES; i++)
    {
        sparkles[i].sprite = NULL;
        sparkles[i].active = FALSE;
    }
    sparkle_timer = 0;

    for (u8 i = 0; i < MAX_EXPLOSIONS; i++)
    {
        explosions[i].sprite = NULL;
        explosions[i].active = FALSE;
    }

    // phase 3 = idle
    shake_timer = 0;
    shake_phase = 3;

    player_init(&game.players[0], 0);
    if (game.num_players == 2)
        player_init(&game.players[1], 1);

    VDP_clearPlane(BG_A, TRUE);
    memset(drawn_cells, GEM_EMPTY, sizeof(drawn_cells));
    PAL_setColor(0, RGB24_TO_VDPCOLOR(0x000000));
}

void game_cleanup(void)
{
    release_effect_sprites();
    murph_cleanup();
    VDP_setVerticalScroll(BG_B, 0);
}

// Called by the scene after it clears BG_A
void game_draw_borders(void)
{
    draw_grid_border(GRID_P1_X, GRID_Y);
    if (game.num_players == 2)
        draw_grid_border(GRID_P2_X, GRID_Y);
}

static void player_init(PlayerData *p, u8 player_number)
{
    memset(p, 0, sizeof(PlayerData));

    p->joypad = (player_number == 0) ? JOY_1 : JOY_2;
    p->previous_input = JOY_readJoypad(p->joypad);
    p->grid_screen_x = (player_number == 0) ? GRID_P1_X : GRID_P2_X;
    p->fall_speed = 30; // frames per row
    p->state = PLAYER_STATE_SPAWN;
}

static void spawn_pair(PlayerData *p)
{
    // Main gem spawns in the top visible row with its partner in the hidden row.
    // A blocked spawn cell is game over, same as the X in Puyo Puyo.
    p->pair.x = GRID_WIDTH / 2;
    p->pair.y = 1;
    p->pair.gem_1 = random_gem();
    p->pair.gem_2 = random_gem();
    p->pair.rotation = ROT_UP;
    p->fall_timer = 0;
    p->chain_count = 0;

    if (check_collision(p, p->pair.x, p->pair.y, p->pair.rotation))
    {
        p->state = PLAYER_STATE_DEAD;
        return;
    }

    p->state = PLAYER_STATE_FALLING;
}

static bool check_collision(PlayerData *p, s16 x, s16 y, u8 rotation)
{
    if (x < 0 || x >= GRID_WIDTH)
        return TRUE;
    if (y >= GRID_HEIGHT)
        return TRUE;
    if (y >= 0 && p->grid[x][y] != GEM_EMPTY)
        return TRUE;

    s16 x2 = get_gem2_x(x, rotation);
    s16 y2 = get_gem2_y(y, rotation);

    if (x2 < 0 || x2 >= GRID_WIDTH)
        return TRUE;
    if (y2 >= GRID_HEIGHT)
        return TRUE;
    if (y2 >= 0 && p->grid[x2][y2] != GEM_EMPTY)
        return TRUE;

    return FALSE;
}

// Rotate around the main gem. If the partner would land in a wall, the floor or
// another gem, kick the pair one cell the other way.
static void try_rotate(PlayerData *p, u8 rotation)
{
    s16 x = p->pair.x;
    s16 y = p->pair.y;

    if (check_collision(p, x, y, rotation))
    {
        x -= get_gem2_x(x, rotation) - x;
        y -= get_gem2_y(y, rotation) - y;
        if (y < 0 || check_collision(p, x, y, rotation))
            return;
    }

    p->pair.x = x;
    p->pair.y = y;
    p->pair.rotation = rotation;
    play_move_sfx();
}

static void place_pair(PlayerData *p)
{
    s16 x1 = p->pair.x;
    s16 y1 = p->pair.y;
    s16 x2 = get_gem2_x(x1, p->pair.rotation);
    s16 y2 = get_gem2_y(y1, p->pair.rotation);

    if (y1 >= 0 && y1 < GRID_HEIGHT)
        p->grid[x1][y1] = p->pair.gem_1;
    if (y2 >= 0 && y2 < GRID_HEIGHT)
        p->grid[x2][y2] = p->pair.gem_2;

    p->gravity_timer = 0;
    p->state = PLAYER_STATE_GRAVITY;
}

static bool do_gravity(PlayerData *p)
{
    bool moved = FALSE;

    // One row per call so the drop animates. Returns FALSE once everything has landed.
    for (s16 x = 0; x < GRID_WIDTH; x++)
    {
        for (s16 y = GRID_HEIGHT - 2; y >= 0; y--)
        {
            if (p->grid[x][y] != GEM_EMPTY && p->grid[x][y + 1] == GEM_EMPTY)
            {
                p->grid[x][y + 1] = p->grid[x][y];
                p->grid[x][y] = GEM_EMPTY;
                moved = TRUE;
            }
        }
    }

    return moved;
}

static void flood_fill(PlayerData *p, s16 x, s16 y, u8 color, u8 visited[GRID_WIDTH][GRID_HEIGHT],
                       u16 *count)
{
    if (x < 0 || x >= GRID_WIDTH || y < 0 || y >= GRID_HEIGHT)
        return;
    if (visited[x][y])
        return;
    if (p->grid[x][y] != color)
        return;

    visited[x][y] = 1;
    (*count)++;

    flood_fill(p, x - 1, y, color, visited, count);
    flood_fill(p, x + 1, y, color, visited, count);
    flood_fill(p, x, y - 1, color, visited, count);
    flood_fill(p, x, y + 1, color, visited, count);
}

static void mark_connected(PlayerData *p, s16 x, s16 y, u8 color)
{
    if (x < 0 || x >= GRID_WIDTH || y < 0 || y >= GRID_HEIGHT)
        return;
    if (p->matched[x][y])
        return;
    if (p->grid[x][y] != color)
        return;

    p->matched[x][y] = 1;

    mark_connected(p, x - 1, y, color);
    mark_connected(p, x + 1, y, color);
    mark_connected(p, x, y - 1, color);
    mark_connected(p, x, y + 1, color);
}

static u16 check_matches(PlayerData *p)
{
    u16 total_matched = 0;
    u8 visited[GRID_WIDTH][GRID_HEIGHT];

    memset(p->matched, 0, sizeof(p->matched));
    memset(visited, 0, sizeof(visited));

    for (s16 x = 0; x < GRID_WIDTH; x++)
    {
        for (s16 y = 0; y < GRID_HEIGHT; y++)
        {
            u8 color = p->grid[x][y];
            if (color != GEM_EMPTY && !visited[x][y])
            {
                u16 count = 0;
                u8 group_visited[GRID_WIDTH][GRID_HEIGHT];
                memset(group_visited, 0, sizeof(group_visited));

                flood_fill(p, x, y, color, group_visited, &count);

                for (s16 vx = 0; vx < GRID_WIDTH; vx++)
                    for (s16 vy = 0; vy < GRID_HEIGHT; vy++)
                        visited[vx][vy] |= group_visited[vx][vy];

                if (count >= MATCH_MIN)
                {
                    mark_connected(p, x, y, color);
                    total_matched += count;
                }
            }
        }
    }

    return total_matched;
}

static void remove_matches(PlayerData *p)
{
    for (s16 x = 0; x < GRID_WIDTH; x++)
    {
        for (s16 y = 0; y < GRID_HEIGHT; y++)
        {
            if (p->matched[x][y])
            {
                p->grid[x][y] = GEM_EMPTY;
            }
        }
    }
}

static void player_update(PlayerData *p)
{
    u16 joy = JOY_readJoypad(p->joypad);
    u16 pressed = joy & ~p->previous_input;
    p->previous_input = joy;

    if (p->state == PLAYER_STATE_DEAD || p->state == PLAYER_STATE_WIN)
        return;

    switch (p->state)
    {
    case PLAYER_STATE_SPAWN:
        spawn_pair(p);
        break;

    case PLAYER_STATE_FALLING:
    {
        if (pressed & BUTTON_LEFT)
        {
            if (!check_collision(p, p->pair.x - 1, p->pair.y, p->pair.rotation))
            {
                p->pair.x--;
                play_move_sfx();
            }
        }
        if (pressed & BUTTON_RIGHT)
        {
            if (!check_collision(p, p->pair.x + 1, p->pair.y, p->pair.rotation))
            {
                p->pair.x++;
                play_move_sfx();
            }
        }

        if (pressed & BUTTON_A)
            try_rotate(p, (p->pair.rotation + 1) % 4);
        if (pressed & BUTTON_B)
            try_rotate(p, (p->pair.rotation + 3) % 4);
        if (joy & BUTTON_DOWN)
            p->fall_timer = p->fall_speed;

        p->fall_timer++;
        if (p->fall_timer >= p->fall_speed)
        {
            p->fall_timer = 0;

            if (!check_collision(p, p->pair.x, p->pair.y + 1, p->pair.rotation))
            {
                p->pair.y++;
            }
            else
            {
                place_pair(p);
            }
        }
        break;
    }

    case PLAYER_STATE_GRAVITY:
        p->gravity_timer++;
        if (p->gravity_timer >= 3)
        {
            p->gravity_timer = 0;
            if (!do_gravity(p))
            {
                p->state = PLAYER_STATE_MATCHING;
            }
        }
        break;

    case PLAYER_STATE_MATCHING:
    {
        u16 matched = check_matches(p);
        if (matched > 0)
        {
            p->chain_count++;

            // 10 points per gem, times the chain step
            u32 points = matched * 10 * p->chain_count;
            p->score += points;

            u8 player_index = (p == &game.players[0]) ? 0 : 1;
            explosion_spawn_for_player(p, player_index);
            play_explosion_sfx();
            shake_start();
            murph_trigger_reaction();

            p->state = PLAYER_STATE_POPPING;
        }
        else
        {
            p->state = PLAYER_STATE_SPAWN;
        }
        break;
    }

    case PLAYER_STATE_POPPING:
    {
        u8 player_index = (p == &game.players[0]) ? 0 : 1;
        if (!explosion_update_for_player(player_index))
        {
            remove_matches(p);
            p->gravity_timer = 0;
            p->state = PLAYER_STATE_GRAVITY;
        }
        break;
    }

    default:
        break;
    }
}

static void draw_gem(s16 screen_x, s16 screen_y, u8 gem_type)
{
    if (gem_type == GEM_EMPTY)
        return;

    s16 tile_x = screen_x / 8;
    s16 tile_y = screen_y / 8;

    u16 gem_position = gem_type - 1;
    u16 base_index = gems_base_tile_index;

    u16 top_left = base_index + (gem_position * 2);
    u16 top_right = base_index + (gem_position * 2) + 1;
    u16 bottom_left = base_index + 16 + (gem_position * 2);
    u16 bottom_right = base_index + 16 + (gem_position * 2) + 1;

    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, 0, FALSE, FALSE, top_left), tile_x, tile_y);
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, 0, FALSE, FALSE, top_right), tile_x + 1, tile_y);
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, 0, FALSE, FALSE, bottom_left), tile_x, tile_y + 1);
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, 0, FALSE, FALSE, bottom_right), tile_x + 1,
                     tile_y + 1);
}

static void clear_gem(s16 screen_x, s16 screen_y)
{
    s16 tile_x = screen_x / 8;
    s16 tile_y = screen_y / 8;

    VDP_setTileMapXY(BG_A, 0, tile_x, tile_y);
    VDP_setTileMapXY(BG_A, 0, tile_x + 1, tile_y);
    VDP_setTileMapXY(BG_A, 0, tile_x, tile_y + 1);
    VDP_setTileMapXY(BG_A, 0, tile_x + 1, tile_y + 1);
}

static void player_draw(PlayerData *p)
{
    s16 fx1 = -1, fy1 = -1, fx2 = -1, fy2 = -1;
    if (p->state == PLAYER_STATE_FALLING)
    {
        fx1 = p->pair.x;
        fy1 = p->pair.y;
        fx2 = get_gem2_x(fx1, p->pair.rotation);
        fy2 = get_gem2_y(fy1, p->pair.rotation);
    }

    // Only touch cells that changed. Rewriting both full grids every frame
    // took most of the frame and halved the speed of 2P games.
    u8(*drawn)[GRID_HEIGHT] = drawn_cells[p - game.players];

    // Row 0 is hidden
    for (s16 x = 0; x < GRID_WIDTH; x++)
    {
        for (s16 y = 1; y < GRID_HEIGHT; y++)
        {
            u8 gem;
            if (x == fx1 && y == fy1)
                gem = p->pair.gem_1;
            else if (x == fx2 && y == fy2)
                gem = p->pair.gem_2;
            else if (p->state == PLAYER_STATE_POPPING && p->matched[x][y])
                gem = GEM_EMPTY; // explosion sprite covers it
            else
                gem = p->grid[x][y];

            if (gem == drawn[x][y])
                continue;
            drawn[x][y] = gem;

            s16 screen_x = p->grid_screen_x + (x * TILE_W);
            s16 screen_y = GRID_Y + ((y - 1) * TILE_H);
            if (gem == GEM_EMPTY)
                clear_gem(screen_x, screen_y);
            else
                draw_gem(screen_x, screen_y, gem);
        }
    }
}

static void sparkle_spawn(void)
{
    if (game.num_players == 0)
        return;

    u8 slot = 255;
    for (u8 i = 0; i < MAX_SPARKLES; i++)
    {
        if (!sparkles[i].active)
        {
            slot = i;
            break;
        }
    }
    if (slot == 255)
        return;

    u8 player_index = (game.num_players == 2) ? (random() % 2) : 0;
    PlayerData *p = &game.players[player_index];

    if (p->state == PLAYER_STATE_DEAD || p->state == PLAYER_STATE_WIN)
        return;

    // Try a few random cells for a gem
    u8 attempts = 10;
    while (attempts--)
    {
        s16 gx = random() % GRID_WIDTH;
        s16 gy = 1 + (random() % GRID_VISIBLE_HEIGHT);

        if (p->grid[gx][gy] != GEM_EMPTY)
        {
            s16 screen_x = p->grid_screen_x + (gx * TILE_W);
            s16 screen_y = GRID_Y + ((gy - 1) * TILE_H);

            u8 corner = random() % 4;
            if (corner & 1)
                screen_x += 8;
            if (corner & 2)
                screen_y += 8;

            // Center the 8x8 sparkle on a corner of the gem
            screen_x -= 4;
            screen_y -= 4;

            if (screen_x >= 0 && screen_y >= 0 && screen_x < 312 && screen_y < 216)
            {
                sparkles[slot].sprite = SPR_addSprite(&sparkle_sprite, screen_x, screen_y,
                                                      TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
                if (sparkles[slot].sprite != NULL)
                {
                    sparkles[slot].x = screen_x;
                    sparkles[slot].y = screen_y;
                    sparkles[slot].timer = 0;
                    sparkles[slot].active = TRUE;
                }
            }
            break;
        }
    }
}

static void sparkle_update(void)
{
    sparkle_timer++;
    if (sparkle_timer >= 45)
    {
        sparkle_timer = 0;
        sparkle_spawn();
    }

    for (u8 i = 0; i < MAX_SPARKLES; i++)
    {
        if (sparkles[i].active)
        {
            sparkles[i].timer++;

            // 8 frames * 3 ticks
            if (sparkles[i].timer >= 24)
            {
                if (sparkles[i].sprite != NULL)
                {
                    SPR_releaseSprite(sparkles[i].sprite);
                    sparkles[i].sprite = NULL;
                }
                sparkles[i].active = FALSE;
            }
        }
    }
}

static void explosion_spawn_for_player(PlayerData *p, u8 player_index)
{
    for (s16 x = 0; x < GRID_WIDTH; x++)
    {
        for (s16 y = 1; y < GRID_HEIGHT; y++)
        {
            if (p->matched[x][y])
            {
                for (u8 i = 0; i < MAX_EXPLOSIONS; i++)
                {
                    if (!explosions[i].active)
                    {
                        s16 screen_x = p->grid_screen_x + (x * TILE_W);
                        s16 screen_y = GRID_Y + ((y - 1) * TILE_H);

                        explosions[i].sprite = SPR_addSprite(&explosion_sprite, screen_x, screen_y,
                                                             TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
                        if (explosions[i].sprite != NULL)
                        {
                            explosions[i].x = screen_x;
                            explosions[i].y = screen_y;
                            explosions[i].timer = 0;
                            explosions[i].active = TRUE;
                            explosions[i].player_index = player_index;
                        }
                        break;
                    }
                }
            }
        }
    }
}

static bool explosion_update_for_player(u8 player_index)
{
    bool any_active = FALSE;

    for (u8 i = 0; i < MAX_EXPLOSIONS; i++)
    {
        if (explosions[i].active && explosions[i].player_index == player_index)
        {
            explosions[i].timer++;

            if (explosions[i].timer >= EXPLOSION_DURATION)
            {
                if (explosions[i].sprite != NULL)
                {
                    SPR_releaseSprite(explosions[i].sprite);
                    explosions[i].sprite = NULL;
                }
                explosions[i].active = FALSE;
            }
            else
            {
                any_active = TRUE;
            }
        }
    }

    return any_active;
}

static void shake_start(void)
{
    shake_timer = 0;
    shake_phase = 0;
}

static void shake_update(void)
{
    if (shake_phase >= 3)
        return;

    shake_timer++;

    // Up 1px, down 1px, back to 0, 6 frames each
    if (shake_timer >= 6)
    {
        shake_timer = 0;
        shake_phase++;

        s16 offset = 0;
        switch (shake_phase)
        {
        case 0:
            offset = -1;
            break;
        case 1:
            offset = 1;
            break;
        case 2:
            offset = 0;
            break;
        default:
            offset = 0;
            break;
        }
        VDP_setVerticalScroll(BG_B, offset);
    }
    else if (shake_phase == 0 && shake_timer == 1)
    {
        VDP_setVerticalScroll(BG_B, -1);
    }
}

static void release_effect_sprites(void)
{
    for (u8 i = 0; i < MAX_SPARKLES; i++)
    {
        if (sparkles[i].sprite != NULL)
            SPR_releaseSprite(sparkles[i].sprite);
        sparkles[i].sprite = NULL;
        sparkles[i].active = FALSE;
    }

    for (u8 i = 0; i < MAX_EXPLOSIONS; i++)
    {
        if (explosions[i].sprite != NULL)
            SPR_releaseSprite(explosions[i].sprite);
        explosions[i].sprite = NULL;
        explosions[i].active = FALSE;
    }
}

void murph_init(void)
{
    PAL_setPalette(PAL2, murph_pal.data, DMA);

    murph_sprite_instance =
        SPR_addSprite(&murph_sprite, MURPH_X, MURPH_Y, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));

    if (murph_sprite_instance != NULL)
    {
        SPR_setAnim(murph_sprite_instance, MURPH_ANIM_IDLE);
        SPR_setFrame(murph_sprite_instance, 0);
        SPR_setVisibility(murph_sprite_instance, VISIBLE);
    }

    murph_anim_state = MURPH_ANIM_IDLE;
    murph_anim_timer = 0;
    murph_blink_timer = 0;
    murph_anim_frame = 0;
}

void murph_update(void)
{
    if (murph_sprite_instance == NULL)
        return;

    switch (murph_anim_state)
    {
    case MURPH_ANIM_IDLE:
        murph_blink_timer++;
        if (murph_blink_timer >= MURPH_BLINK_INTERVAL)
        {
            murph_anim_state = MURPH_ANIM_BLINK;
            murph_anim_timer = 0;
            murph_anim_frame = 0;
            SPR_setAnim(murph_sprite_instance, MURPH_ANIM_BLINK);
            SPR_setFrame(murph_sprite_instance, 0);
        }
        break;

    case MURPH_ANIM_BLINK:
        murph_anim_timer++;
        if (murph_anim_timer >= MURPH_FRAME_SPEED)
        {
            murph_anim_timer = 0;
            murph_anim_frame++;
            if (murph_anim_frame >= MURPH_BLINK_FRAMES)
            {
                murph_anim_state = MURPH_ANIM_IDLE;
                murph_blink_timer = 0;
                murph_anim_frame = 0;
                SPR_setAnim(murph_sprite_instance, MURPH_ANIM_IDLE);
                SPR_setFrame(murph_sprite_instance, 0);
            }
            else
            {
                SPR_setFrame(murph_sprite_instance, murph_anim_frame);
            }
        }
        break;

    case MURPH_ANIM_DIZZY:
        murph_anim_timer++;
        if (murph_anim_timer >= MURPH_FRAME_SPEED)
        {
            murph_anim_timer = 0;
            murph_anim_frame++;
            if (murph_anim_frame >= MURPH_DIZZY_FRAMES)
            {
                murph_anim_frame = 0;
            }
            SPR_setFrame(murph_sprite_instance, murph_anim_frame);
        }

        // Stays dizzy on the game over screen
        murph_blink_timer++;
        if (murph_blink_timer >= MURPH_DIZZY_DURATION && !game.game_over)
        {
            murph_anim_state = MURPH_ANIM_IDLE;
            murph_blink_timer = 0;
            murph_anim_timer = 0;
            murph_anim_frame = 0;
            SPR_setAnim(murph_sprite_instance, MURPH_ANIM_IDLE);
            SPR_setFrame(murph_sprite_instance, 0);
        }
        break;
    }
}

void murph_cleanup(void)
{
    if (murph_sprite_instance != NULL)
    {
        SPR_releaseSprite(murph_sprite_instance);
        murph_sprite_instance = NULL;
    }
}

static void murph_trigger_reaction(void)
{
    if (murph_sprite_instance == NULL)
        return;

    murph_anim_state = MURPH_ANIM_DIZZY;
    murph_anim_timer = 0;
    murph_blink_timer = 0;
    murph_anim_frame = 0;
    SPR_setAnim(murph_sprite_instance, MURPH_ANIM_DIZZY);
    SPR_setFrame(murph_sprite_instance, 0);
}

void game_update(void)
{
    if (game.game_over)
    {
        murph_update();
        return;
    }

    shake_update();

    sparkle_update();

    murph_update();

    for (u8 i = 0; i < game.num_players; i++)
    {
        player_update(&game.players[i]);

        if (game.players[i].state == PLAYER_STATE_DEAD)
        {
            game.game_over = TRUE;
            game.winner = (i == 0) ? 1 : 0;

            if (game.num_players == 1)
                game.winner = 255;
            else
                game.players[game.winner].state = PLAYER_STATE_WIN;

            // Effects stop updating once the game is over, so clear them now
            // instead of leaving looping sprites and a shaken background.
            release_effect_sprites();
            shake_phase = 3;
            VDP_setVerticalScroll(BG_B, 0);

            play_gameover_sfx();
            murph_trigger_reaction();
            break;
        }
    }
}

void game_draw(void)
{
    for (u8 i = 0; i < game.num_players; i++)
    {
        player_draw(&game.players[i]);
    }

    char score_string[12];
    if (game.num_players == 1)
    {
        sprintf(score_string, "%lu", game.players[0].score);
        VDP_drawText(score_string, 18, 3);
    }
    else
    {
        VDP_drawText("VS", 19, 3);
        sprintf(score_string, "%lu", game.players[0].score);
        VDP_drawText(score_string, 15, 5);
        sprintf(score_string, "%lu", game.players[1].score);
        VDP_drawText(score_string, 20, 5);
    }

    if (game.game_over)
    {
        if (game.num_players == 1)
        {
            VDP_drawText("GAME OVER", 15, 7);
        }
        else
        {
            if (game.winner == 0)
                VDP_drawText("P1 WINS!", 16, 7);
            else
                VDP_drawText("P2 WINS!", 16, 7);
        }
        VDP_drawText("PRESS", 17, 9);
        VDP_drawText("START", 17, 10);
    }

    SPR_update();
}
