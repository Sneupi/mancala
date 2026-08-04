#pragma once

#define P1S 0  // Pit 1 Start
#define P1E 5  // Pit 1 End
#define S1 6   // Store 1
#define P2S 7  // Pit 2 Start
#define P2E 12 // Pit 2 End
#define S2 13  // Store 2

#define STORE(turn) ((turn) ? S2 : S1)       // Store of current turn
#define PIT_START(turn) ((turn) ? P2S : P1S) // Pit start of current turn
#define PIT_END(turn) ((turn) ? P2E : P1E)   // Pit end of current turn

#define NEW_BOARD {{4, 4, 4, 4, 4, 4, 0, 4, 4, 4, 4, 4, 4, 0}, 0}

typedef struct
{
    /*
     * MANCALA BOARD
     *
     * 13  12   11   10    9    8    7
     *┌──┬────┬────┬────┬────┬────┬────┬──┐
     *│  │    │    │    │    │    │    │  │
     *│S2├────┤────┤────┤────┤────┤────┤S1│
     *│  │    │    │    │    │    │    │  │
     *└──┴────┴────┴────┴────┴────┴────┴──┘
     *     0    1    2    3    4    5    6
     */
    int b[14];
    int turn; // 0 (P1), 1 (P2)
} GameState;

// GAME LOGIC =================================================================

int is_move_legal(int i, GameState state);
int is_terminal(GameState state);
int is_winner_p1(GameState state);
GameState apply_move(int i, GameState state);

// AI =========================================================================

int heuristic(GameState state, int maximizingPlayer);
int minimax(GameState state, int depth, int maximizingPlayer);
int pick_move(GameState state, int lookahead);

// CONTROL ====================================================================

int touch_read_move(u32 pressed);

// DISPLAY ====================================================================

void print_console(GameState s);