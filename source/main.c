/*---------------------------------------------------------------------------------

Mancala for NDS

---------------------------------------------------------------------------------*/
#include <nds.h>
#include <stdio.h>
#include "game.h"
#include "io.h"
#include "sprites.h"
#include "game.h"

// auto-generated with grit
#include "wood.h"
#include "wood2.h"
#include "seed.h"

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

// mancala graphics & game state
PrintConsole console;
int wood, wood2;
Sprite sprites[48]; // seeds
GameState state = NEW_BOARD;

Zone seedZone(int index, Zone z)
{
	// rezone to acceptable visual range
	// seed sprites should fall between
	z.x1 -= 16;
	z.y1 -= 16;

	// upper rows
	if (index >= 6 && index <= 13)
	{
		// trim top
		z.x0 += 4;
		z.y0 += 40;
		if (index != 13 && index != 6)
		{
			// trim bottom
			z.x1 -= 6;
			z.y1 -= 8;
		}
	}
	// lower rows
	if (index == 13 || (index >= 0 && index <= 6))
	{
		if (index != 13 && index != 6)
		{
			// trim top
			z.x0 += 4;
			z.y0 += 6;
		}
		// trim bottom
		z.x1 -= 6;
		z.y1 -= 40;
	}
	return z;
}

bool mc_isAnimating()
{
	for (int i = 0; i < 48; i++)
	{
		// at least one seed sprite is still moving about
		if ((sprites[i].xf - sprites[i].x) || (sprites[i].yf - sprites[i].y))
			return true;
	}
	return false;
}

bool mc_isGraphicsMatchState()
{
	int oldB[14] = {0}; // game board as displayed by sprites

	// determine pits associated with each seed
	for (int i = 0; i < 48; i++)
	{
		int pitIndex = pixel_to_index(sprites[i].x, sprites[i].y);
		if (pitIndex < 0 || pitIndex > 13)
			return false;
		oldB[pitIndex]++;
	}
	// determine if sprites reflect game state
	for (int i = 0; i < 14; i++)
		if (oldB[i] != state.b[i])
			return false;
	return true;
}

static void mc_randomSeedPoint(int pitIndex, int *x, int *y)
{
	Zone zone = seedZone(pitIndex, index_to_zone(pitIndex));
	*x = zone.x0 + (rand() % (zone.x1 - zone.x0));
	*y = zone.y0 + (rand() % (zone.y1 - zone.y0));
}

void mc_redistSeeds()
{
	if (mc_isGraphicsMatchState())
		return;

	int occupied[14] = {0};
	int excess[14] = {0};
	int deficit[14] = {0};
	int spriteZone[48];

	// determine where each sprite currently lives
	for (int i = 0; i < 48; i++)
	{
		int pitIndex = pixel_to_index(sprites[i].x, sprites[i].y);
		spriteZone[i] = pitIndex;
		if (pitIndex >= 0 && pitIndex <= 13)
			occupied[pitIndex]++;
	}

	// compute surplus and shortage for each board zone
	for (int i = 0; i < 14; i++)
	{
		excess[i] = occupied[i] - state.b[i];
		deficit[i] = state.b[i] - occupied[i];
	}

	int targetZone = 0;
	for (int i = 0; i < 48; i++)
	{
		int sourceZone = spriteZone[i];
		if (sourceZone < 0 || sourceZone > 13)
			continue;

		// only move sprites out of zones that currently have too many seeds
		if (excess[sourceZone] <= 0)
			continue;

		while (targetZone < 14 && deficit[targetZone] <= 0)
			targetZone++;

		if (targetZone >= 14)
			break;

		mc_randomSeedPoint(targetZone, &sprites[i].xf, &sprites[i].yf);
		excess[sourceZone]--;
		deficit[targetZone]--;
	}
}

void mc_initGraphics()
{

	// config NDS video mode for main & sub engines
	lcdMainOnBottom();
	videoSetMode(MODE_3_2D | DISPLAY_SPR_1D_LAYOUT | DISPLAY_SPR_ACTIVE);
	videoSetModeSub(MODE_3_2D);

	// config VRAM banks for main & sub engines
	vramSetBankA(VRAM_A_MAIN_BG);
	vramSetBankB(VRAM_B_MAIN_SPRITE);
	vramSetBankC(VRAM_C_SUB_BG);

	// Enable extended palettes for my very colorful backgrounds.
	// Allows bg palette separation from console (which takes over BG_PALETTE)
	bgExtPaletteEnable();
	bgExtPaletteEnableSub();

	// assign backgrounds (console gets its own bg)
	consoleInit(&console, 0, BgType_Text4bpp, BgSize_T_256x256, 26, 4, true, true);
	wood = bgInit(1, BgType_Text8bpp, BgSize_T_256x256, 25, 0);
	wood2 = bgInitSub(1, BgType_Text8bpp, BgSize_T_256x256, 25, 0);
	bgSetPriority(console.bgId, 0);
	bgSetPriority(wood, 1);
	bgSetPriority(wood2, 0);

	// copy graphics & maps to vram
	dmaCopy(woodTiles, bgGetGfxPtr(wood), woodTilesLen);
	dmaCopy(woodMap, bgGetMapPtr(wood), woodMapLen);
	dmaCopy(wood2Tiles, bgGetGfxPtr(wood2), wood2TilesLen);
	dmaCopy(wood2Map, bgGetMapPtr(wood2), wood2MapLen);
	dmaCopy(seedTiles, SPRITE_GFX, seedTilesLen); // offset 0 since only sprite in game

	// copy sprite palettes
	dmaCopy(seedPal, SPRITE_PALETTE, seedPalLen); // since only sprite in game

	// copy background palettes using ext'd palette area
	// there are 16 256-color palettes per bg
	// use '-mp #' to make grit use # for the slot number
	// we used '-mp 12' for this bg for demonstrative purposes
	vramSetBankE(VRAM_E_LCD);								 // used as VRAM_E_BG_EXT_PALETTE (must init lcd mode prior to write)
	vramSetBankH(VRAM_H_LCD);								 // used as VRAM_H_SUB_BG_EXT_PALETTE (must init lcd mode prior to write)
	dmaCopy(woodPal, &VRAM_E_EXT_PALETTE[1][0], woodPalLen); // bg 1, slot 0
	dmaCopy(wood2Pal, &VRAM_H_EXT_PALETTE[1][0], wood2PalLen);
	vramSetBankE(VRAM_E_BG_EXT_PALETTE); // now we can set into ext palette mode
	vramSetBankH(VRAM_H_SUB_BG_EXT_PALETTE);

	// init seed sprite array (6 pits x 4 seed/pit = 48 seeds)
	initOAM();
	int seedID = 0;
	for (int pit = 0; pit < 14; pit++)
	{
		// skip player stores (not a pit)
		if (pit == S1 || pit == S2)
			continue;

		// place 4 seeds per pit
		Zone zone = seedZone(pit, index_to_zone(pit));
		for (int i = 0; i < 4; i++)
		{
			sprites[seedID].x = zone.x0 + (rand() % (zone.x1 - zone.x0));
			sprites[seedID].y = zone.y0 + (rand() % (zone.y1 - zone.y0));
			sprites[seedID].xf = zone.x0 + (rand() % (zone.x1 - zone.x0));
			sprites[seedID].yf = zone.y0 + (rand() % (zone.y1 - zone.y0));

			sprites[seedID].oam = &OAMCopy[seedID]; // reserve oam slot for this seed
			sprites[seedID].gfxID = 0;				// first/only sprite gfx (slot 0)

			// set up our sprites OAM entry attributes
			sprites[seedID].oam->attribute[0] = ATTR0_COLOR_16 | ATTR0_SQUARE;
			sprites[seedID].oam->attribute[1] = ATTR1_SIZE_16;
			sprites[seedID].oam->attribute[2] = sprites[seedID].gfxID | ATTR2_PRIORITY(1); // behind console, in front of board
			seedID++;
		}
	}
}

void mc_updateGraphics()
{
	for (int i = 0; i < 48; i++)
		MoveSprite(&sprites[i]);
	updateOAM();
}

int main(int argc, char *argv[])
{
	// SETUP
	mc_initGraphics();

	while (pmMainLoop())
	{
		swiWaitForVBlank();

		// DISPLAY
		mc_updateGraphics();
		print_console(state);

		// INPUTS
		scanKeys();
		u32 pressed = keysDown();

		// GAME MOVE SELECT
		if (!mc_isAnimating() && !is_terminal(state))
		{
			// PLAYER 2 (AI)
			if (state.turn == 1)
				state = apply_move(pick_move(state, 5), state);
			// PLAYER 1 (if touchpad ready)
			else if (pressed & KEY_TOUCH)
				state = apply_move(touch_read_move(pressed), state);

			// update gfx state to new state
			mc_redistSeeds();
		}
	}
	return 0;
}