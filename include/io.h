#pragma once

#include <nds.h>
#include "game.h"

typedef struct
{
    int x0;
    int x1;
    int y0;
    int y1;
} Zone;

// UTILITY ====================================================================

int pixel_to_index(int px, int py);
Zone index_to_zone(int boardIndex);

// CONTROL ====================================================================

int touch_read_move(u32 pressed);

// DISPLAY ====================================================================

void print_console(GameState s);