/*---------------------------------------------------------------------------------

Mancala for NDS

---------------------------------------------------------------------------------*/
#include <nds.h>
#include <stdio.h>
#include "game.h"

//---------------------------------------------------------------------------------
int main(int argc, char *argv[])
{
	//---------------------------------------------------------------------------------

	consoleDemoInit();

	GameState state = NEW_BOARD;

	while (pmMainLoop())
	{
		swiWaitForVBlank();

		// Debug board (text-based) w touchscreen controls
		run_console(&state);
	}

	return 0;
}
