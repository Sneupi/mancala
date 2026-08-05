#pragma once

#include <nds.h>

typedef struct
{
    int x, y;         // screen co-ordinates
    int xf, yf;       // final x, y (destination)
    SpriteEntry *oam; // pointer to the sprite attributes in OAM
    int gfxID;        // graphics lovation
} Sprite;

// OAM is double buffered for clean output
// Contents are copied to real OAM via updateOAM()
extern SpriteEntry OAMCopy[128];

void MoveSprite(Sprite *sp);
void initOAM();
void updateOAM(void);