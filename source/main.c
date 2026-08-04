/*---------------------------------------------------------------------------------

Mancala for NDS

---------------------------------------------------------------------------------*/
#include <nds.h>
#include <stdio.h>
#include "game.h"

// auto-generated with grit
#include "wood.h"
#include "wood2.h"

// NOTE: Background map allocation (mapBase) is chunked into 2KB blocks,
//       while tile/gfx allocation (tileBase) is chunked into 16KB blocks.
// +------------------+
// | BANK A (MAIN BG) |
// +----------------------------------------------------------------------+
// | OFFSET | BASE INDEX  | ASSIGNED TO          | RANGE        | SIZE    |
// |--------|-------------|----------------------|--------------|---------|
// | 0 KB   | Tile Base 0 | BG 3 Tiles (board)   | 0KB - 50KB   | 49.2 KB |
// | 50 KB  | Map Base 25 | BG 3 Map   (board)   | 50KB - 52KB  | 1.5 KB  |
// | 52 KB  | Map Base 26 | BG 0 Map   (console) | 52KB - 54KB  | <= 2KB  |
// | 64 KB  | Tile Base 4 | BG 0 Tiles (console) | 64KB - 80KB  | <= 16KB |
// | 80 KB  | -           | -                    | 80KB - 128KB | -       |
// +----------------------------------------------------------------------+

int main(int argc, char *argv[])
{
	// SETUP
	GameState state = NEW_BOARD;
	PrintConsole console;
	int wood, wood2;

	// Set bottom as main
	lcdMainOnBottom();

	// engine & vram config
	videoSetMode(MODE_3_2D);
	videoSetModeSub(MODE_3_2D);
	vramSetBankA(VRAM_A_MAIN_BG);
	vramSetBankC(VRAM_C_SUB_BG);

	// Enable extended palettes for my very colorful backgrounds.
	// Allows bg palette separation from console (which takes over BG_PALETTE)
	bgExtPaletteEnable();
	bgExtPaletteEnableSub();

	// assign backgrounds (console gets its own bg)
	consoleInit(&console, 0, BgType_Text4bpp, BgSize_T_256x256, 26, 4, true, true);
	wood = bgInit(1, BgType_Text8bpp, BgSize_T_256x256, 25, 0);
	wood2 = bgInitSub(1, BgType_Text8bpp, BgSize_T_256x256, 25, 0);

	// copy graphics & maps to vram
	dmaCopy(woodTiles, bgGetGfxPtr(wood), woodTilesLen);
	dmaCopy(woodMap, bgGetMapPtr(wood), woodMapLen);
	dmaCopy(wood2Tiles, bgGetGfxPtr(wood2), wood2TilesLen);
	dmaCopy(wood2Map, bgGetMapPtr(wood2), wood2MapLen);

	// copy palettes to ext'd palette area
	// there are 16 256-color palettes per bg
	// use '-mp #' to make grit use # for the slot number
	// we used '-mp 12' for this bg for demonstrative purposes

	vramSetBankE(VRAM_E_LCD);								 // write via LCD mode
	vramSetBankH(VRAM_H_LCD);								 
	dmaCopy(woodPal, &VRAM_E_EXT_PALETTE[1][0], woodPalLen); // bg 1, slot 0
	dmaCopy(wood2Pal, &VRAM_H_EXT_PALETTE[1][0], wood2PalLen);
	vramSetBankE(VRAM_E_BG_EXT_PALETTE);					 // now we can set into palette mode
	vramSetBankH(VRAM_H_SUB_BG_EXT_PALETTE);					 

	while (pmMainLoop())
	{
		swiWaitForVBlank();

		// DISPLAY
		bgUpdate();
		print_console(state);

		// INPUTS
		scanKeys();
		u32 pressed = keysDown();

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