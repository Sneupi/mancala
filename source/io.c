// I/O for Mancala DS

#include <stdio.h>
#include "io.h"

// UTILITY ====================================================================

Zone index_to_zone(int boardIndex)
{
    Zone zone;
    if (boardIndex >= 0 && boardIndex <= 6)
    {
        zone.x0 = (boardIndex + 1) * 32;
        zone.x1 = zone.x0 + 32;
        zone.y0 = (boardIndex == 6) ? 0 : 96;
        zone.y1 = 192;
    }
    else if (boardIndex >= 7 && boardIndex <= 13)
    {
        zone.x0 = (13 - boardIndex) * 32;
        zone.x1 = zone.x1 + 32;
        zone.y0 = 0;
        zone.y1 = (boardIndex == 13) ? 192 : 96;
    }
    return zone;
}

int pixel_to_index(int px, int py)
{
    // 256x192 screen to 8x2 grid
    // | (0,0) | (0,1) | (0,2) | (0,3) | (0,4) | (0,5) | (0,6) | (0,7) |
    // | (1,0) | (1,1) | (1,2) | (1,3) | (1,4) | (1,5) | (1,6) | (1,7) |
    int col = px / 32;
    int row = py / 96;

    // to board indices
    // | 13 | 12 | 11 | 10 |  9 |  8 |  7 |  6 |
    // | 13 |  0 |  1 |  2 |  3 |  4 |  5 |  6 |
    if (col < 0 || col > 7)
        return -1; // Out of bounds check

    if (row == 0)
    {
        return 13 - col;
    }
    else if (row == 1)
    {
        return (col == 0) ? 13 : (col - 1);
    }

    return -1; // Invalid row
}

// CONTROL ====================================================================

int touch_read_move(u32 pressed)
{
    touchPosition touch;
    touchRead(&touch);
    return pixel_to_index(touch.px, touch.py);
}

// DISPLAY ====================================================================

void print_console(GameState s)
{
    if (is_terminal(s))
        iprintf("\x1b[1;1H[GAME OVER] P%d WINS", !is_winner_p1(s) + 1);
    else
        iprintf("\x1b[1;1HPLAYER %d's TURN", s.turn + 1);

    // P2 store (leftmost), P2 pits
    iprintf("\x1b[4;1H%2d  %2d  %2d  %2d  %2d  %2d  %2d",
            s.b[13], s.b[12], s.b[11], s.b[10],
            s.b[9], s.b[8], s.b[7]);

    // P1 pits, P1 store (rightmost)
    iprintf("\x1b[19;5H%2d  %2d  %2d  %2d  %2d  %2d  %2d",
            s.b[0], s.b[1], s.b[2], s.b[3],
            s.b[4], s.b[5], s.b[6]);
}