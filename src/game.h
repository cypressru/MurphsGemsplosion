#ifndef GEMSPLOSION_GAME_H
#define GEMSPLOSION_GAME_H

#include <genesis.h>

// 6x12 like Puyo Puyo, plus a hidden row 0 on top
#define GRID_WIDTH 6
#define GRID_HEIGHT 13
#define GRID_VISIBLE_HEIGHT 12

#define GEM_EMPTY 0
#define GEM_RED 1
#define GEM_BLUE 2
#define GEM_GREEN 3
#define GEM_YELLOW 4
#define GEM_PINK 5
#define GEM_COUNT 5

#define MATCH_MIN 4

// Gem size in pixels
#define TILE_W 16
#define TILE_H 16

// Grid origins in pixels. The 96px gap between them holds the score and Murph.
#define GRID_P1_X 16
#define GRID_P2_X 208
#define GRID_Y 16

// Where the partner gem sits relative to the main gem
#define ROT_UP 0
#define ROT_RIGHT 1
#define ROT_DOWN 2
#define ROT_LEFT 3

typedef enum
{
    PLAYER_STATE_SPAWN,
    PLAYER_STATE_FALLING, // player has control
    PLAYER_STATE_MATCHING,
    PLAYER_STATE_POPPING,
    PLAYER_STATE_GRAVITY,
    PLAYER_STATE_DEAD,
    PLAYER_STATE_WIN
} PlayerState;

typedef struct
{
    s16 x; // main gem, grid cells
    s16 y;
    u8 gem_1; // main
    u8 gem_2; // partner
    u8 rotation;
} FallingPair;

typedef struct
{
    u8 grid[GRID_WIDTH][GRID_HEIGHT];
    u8 matched[GRID_WIDTH][GRID_HEIGHT]; // gems popping this step
    FallingPair pair;
    PlayerState state;
    u16 fall_timer;
    u16 fall_speed; // frames per row
    u16 gravity_timer;
    u32 score;
    u16 previous_input;
    u8 chain_count;
    u8 joypad;
    s16 grid_screen_x;
} PlayerData;

typedef enum
{
    MODE_1P,
    MODE_2P
} GameMode;

typedef struct
{
    PlayerData players[2];
    u8 num_players;
    bool game_over;
    u8 winner; // player index, 255 in 1P
} GameData;

extern GameData game;

void game_init(GameMode mode);
void game_cleanup(void);
void game_update(void);
void game_draw(void);

void audio_init(void);
void game_draw_borders(void);
void play_explosion_sfx(void);

// Murph is shared with the menu scene
void murph_init(void);
void murph_update(void);
void murph_cleanup(void);

#endif // GEMSPLOSION_GAME_H
