// 5 gems side by side, 16x16 each

TILESET gems_tileset "gems_sheet.png" NONE NONE
PALETTE gems_pal "gems_sheet.png"

// 3x3 nine-slice border
TILESET border_tileset "border_tiles.png" NONE NONE
PALETTE border_pal "border_tiles.png"

// 8 frames, 8x8. White is color 15 (PAL0 font white)
SPRITE sparkle_sprite "sparkle_sheet.png" 1 1 FAST 3

// 6 frames, 16x16. Colors are in 6-15 so it can share PAL2 with Murph
SPRITE explosion_sprite "explosion_sheet.png" 2 2 FAST 5
PALETTE explosion_pal "explosion_sheet.png"

// 48x64, 7 frames per row: idle, blink, dizzy. Animated by hand (time 0)
SPRITE murph_sprite "murph_sheet.png" 6 8 FAST 0
PALETTE murph_pal "murph_sheet.png"

// Full-screen backgrounds
IMAGE background_img "Background.png" BEST

IMAGE title_img "title.png" BEST

// Title intro words
IMAGE controlled_img "controlled.png" BEST
IMAGE detonation_img "detonation.png" BEST

IMAGE press_start_img "press_start.png" BEST

// 256x256
IMAGE psyops_logo_img "psyops_logo.png" BEST

XGM bgm_music "../assets/music/CypressGenesisSong.vgm"

WAV sfx_move "../assets/sfx/MoveorTurnBlock.wav" XGM
WAV sfx_gameover "../assets/sfx/GameOverGenesisGame.wav" XGM
WAV sfx_explosion "../assets/sfx/ExplosionGenesisGame.wav" XGM
