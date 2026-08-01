#include <stdio.h>
#include <limits.h>
#include <nds.h>
#include "game.h"

int sum(int i, int j, int *arr)
{
    int sum = 0;
    for (; i < j; i++)
        sum += arr[i];
    return sum;
}

// GAME LOGIC =================================================================

int is_move_legal(int move, GameState s)
{
    // if in a non-zero pit of the current player, return true, else false
    return (s.b[move] > 0) &&
           ((s.turn == 0 && move >= P1S && move <= P1E) ||
            (s.turn == 1 && move >= P2S && move <= P2E));
}

int is_terminal(GameState s)
{
    // if either players pits are empty, return true, else false
    return !(s.b[0] | s.b[1] | s.b[2] | s.b[3] | s.b[4] | s.b[5]) ||
           !(s.b[7] | s.b[8] | s.b[9] | s.b[10] | s.b[11] | s.b[12]);
}

int is_winner_p1(GameState s)
{
    // store p1 > store p2
    return s.b[S1] > s.b[S2];
}

GameState apply_move(int move, GameState s)
{
    // check legality
    if (!is_move_legal(move, s))
        return s;

    // do procedure
    int seeds = s.b[move];
    s.b[move] = 0;

    while (seeds)
    {
        move = (move + 1) % 14;

        // skip opponent store
        if (move == STORE(!s.turn))
            continue;

        // special cond. capture
        if (seeds == 1 &&
            s.b[move] == 0 &&
            s.b[12 - move] != 0 &&
            move >= PIT_START(s.turn) &&
            move <= PIT_END(s.turn))
        {
            // place opposite seeds (+ my 1 seed) into store
            s.b[STORE(s.turn)] += 1 + s.b[12 - move];
            s.b[12 - move] = 0;
        }
        else
            s.b[move] += 1;

        seeds -= 1;
    }

    // special cond. free turn (if in store, skip opp)
    if (move != STORE(s.turn))
        s.turn = !s.turn;

    // check terminal cond.
    if (is_terminal(s))
    {
        // end of game, sweep pits to stores
        for (int i = P1S; i <= P1E; i++)
        {
            s.b[S1] += s.b[i];
            s.b[i] = 0;
        }
        for (int i = P2S; i <= P2E; i++)
        {
            s.b[S2] += s.b[i];
            s.b[i] = 0;
        }
    }

    return s;
}

// AI =========================================================================

int heuristic(GameState s, int maximizingPlayer)
{
    const int score_scale = 10;
    const int outer_scale = 3;
    const int safe_scale = 2;

    // Heuristic function: weighted score with board control
    int p2_score = s.b[13];
    int p1_score = s.b[6];
    int score_diff = (p2_score - p1_score) * score_scale;
    if (maximizingPlayer == 0)
        score_diff = -score_diff; // og calc favors P2, flip if maxing P1

    // Positional bonus: seeds in outer pits (closer to store)
    int p2_outer = sum(10, 13, s.b); // pits 10, 11, 12
    int p1_outer = sum(3, 6, s.b);   // pits 3, 4, 5
    int outer_bonus = (p2_outer - p1_outer) * outer_scale;
    if (maximizingPlayer == 0)
        outer_bonus = -outer_bonus; // og calc favors P2, flip if maxing P1

    // Defensive factor: protect against opponent capturing
    int p2_safe = sum(7, 10, s.b); // pits 7, 8, 9(harder to capture)
    int p1_safe = sum(0, 3, s.b);  // pits 0, 1, 2
    int safe_bonus = (p2_safe - p1_safe) * safe_scale;
    if (maximizingPlayer == 0)
        safe_bonus = -safe_bonus; // og calc favors P2, flip if maxing P1

    return score_diff + outer_bonus + safe_bonus;
}

int minimax(GameState state, int depth, int maximizingPlayer)
{
    // https://en.wikipedia.org/wiki/Minimax#Pseudocode

    GameState children[6] = {0};
    int numChildren = 0;

    // generate children (state transitions)
    for (int i = 0; i < 14; i++)
    {
        if (is_move_legal(i, state))
        {
            children[numChildren] = apply_move(i, state);
            numChildren++;
        }
    }

    // minimax algo
    if (depth == 0 || !numChildren)
        return heuristic(state, maximizingPlayer);

    if (maximizingPlayer == state.turn)
    {
        int value = INT_MIN;
        for (int i = 0; i < numChildren; i++)
        {
            int mnmx = minimax(children[i], depth - 1, maximizingPlayer);
            value = (mnmx > value) ? mnmx : value;
        }
        return value;
    }

    else
    {
        // (* minimizing player *)
        int value = INT_MAX;
        for (int i = 0; i < numChildren; i++)
        {
            int mnmx = minimax(children[i], depth - 1, maximizingPlayer);
            value = (mnmx < value) ? mnmx : value;
        }
        return value;
    }
}

int pick_move(GameState state, int lookahead)
{
    int bestMove = -1;
    int bestValue = INT_MIN;

    for (int move = 0; move < 14; move++)
    {
        if (!is_move_legal(move, state))
            continue;

        int value = minimax(apply_move(move, state), lookahead, state.turn);
        if (bestMove == -1 || value > bestValue)
        {
            bestValue = value;
            bestMove = move;
        }
    }

    return bestMove;
}

// CONTROL ====================================================================

int touch_read_move(u32 pressed)
{
    touchPosition touch;
    touchRead(&touch);

    // 256x192 screen to 8x2 grid
    int x = touch.px / 32;
    int y = touch.py / 96;
    // remap 0->1, 7->6 (nearest pit)
    if (x == 0)
        x = 1;
    if (x == 7)
        x = 6;
    // remap range [1,6] to [0,5]
    x--;
    // calc array index (move) from coords
    return (y) ? x : 12 - x;
}

// DEBUG ======================================================================

void print_debug(GameState s)
{
    iprintf("\x1b[0;0H");
    if (is_terminal(s))
        iprintf("\n[GAME OVER] P%d WINS\n\n", !is_winner_p1(s) + 1);
    else
        iprintf("\nPLAYER %d's TURN\n\n", s.turn + 1);
    iprintf(" P2  12  11  10   9   8   7\n");
    iprintf("+--+---+---+---+---+---+---+--+\n");
    iprintf("|  |   |   |   |   |   |   |  |\n");
    iprintf("|  |   |   |   |   |   |   |  |\n");
    iprintf("|  |   |   |   |   |   |   |  |\n");
    iprintf("|%2d|%2d |%2d |%2d |%2d |%2d |%2d |  |\n",
            s.b[13], s.b[12], s.b[11], s.b[10],
            s.b[9], s.b[8], s.b[7]);
    iprintf("|  |   |   |   |   |   |   |  |\n");
    iprintf("|  |   |   |   |   |   |   |  |\n");
    iprintf("|  |   |   |   |   |   |   |  |\n");
    iprintf("|  |---+---+---+---+---+---|  |\n");
    iprintf("|  |   |   |   |   |   |   |  |\n");
    iprintf("|  |   |   |   |   |   |   |  |\n");
    iprintf("|  |   |   |   |   |   |   |  |\n");
    iprintf("|  |%2d |%2d |%2d |%2d |%2d |%2d |%2d|\n",
            s.b[0], s.b[1], s.b[2], s.b[3],
            s.b[4], s.b[5], s.b[6]);
    iprintf("|  |   |   |   |   |   |   |  |\n");
    iprintf("|  |   |   |   |   |   |   |  |\n");
    iprintf("|  |   |   |   |   |   |   |  |\n");
    iprintf("+--+---+---+---+---+---+---+--+\n");
    iprintf("     0   1   2   3   4   5  P1\n");
}
