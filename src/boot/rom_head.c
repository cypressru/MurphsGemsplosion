#include "genesis.h"

// Header fields are fixed width with no NUL terminator, which GCC 15 warns about
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunterminated-string-initialization"

__attribute__((externally_visible)) const ROMHeader rom_header = {
#if (ENABLE_BANK_SWITCH != 0)
    "SEGA SSF        ",
#elif (MODULE_MEGAWIFI != 0)
    "SEGA MEGAWIFI   ",
#else
    "SEGA MEGA DRIVE ",
#endif
    "(C)PSYOPS S.2026",
    "Murph's Gemsplosion: Controlled Detonation     ",
    "Murph's Gemsplosion: Controlled Detonation     ",
    "GM 00000000-00",
    0x000,
    "JD              ",
    0x00000000,
#if (ENABLE_BANK_SWITCH != 0)
    0x003FFFFF,
#else
    0x000FFFFF,
#endif
    0xE0FF0000,
    0xE0FFFFFF,
    "RA",
    0xF820,
    0x00200000,
    0x0020FFFF,
    "            ",
    "Puzzle game by Psyops Studio           ",
    "JUE             "};

#pragma GCC diagnostic pop
