/*---------------------------------------------------------------------------------

Mancala for NDS

---------------------------------------------------------------------------------*/
#include <nds.h>
#include <stdio.h>
#include "game.h"

int main(int argc, char *argv[])
{
	// SETUP
	consoleDemoInit();
	GameState state = NEW_BOARD;

	// LOOP
	while (pmMainLoop())
	{
		swiWaitForVBlank();

		// INPUTS
		scanKeys();
		u32 pressed = keysDown();

		// DEBUG
		print_debug(state);

		if (!is_terminal(state))
		{
			// PLAYER 2 (AI)
			if (state.turn == 1)
				state = apply_move(pick_move(state, 5), state);
			// PLAYER 1 (if touchpad ready)
			else if (pressed & KEY_TOUCH)
				state = apply_move(touch_read_move(pressed), state);
		}
	}
	return 0;
}
