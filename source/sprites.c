#include "sprites.h"

SpriteEntry OAMCopy[128];

void MoveSprite(Sprite *sp)
{
    // s-shaped velocity curve
    const int frac = 20;
    int xdiff = (sp->xf - sp->x);
    // if not at dest, increment x
    if (xdiff)
    {
        // if diff too small, shift by 1 or -1
        if (xdiff < frac)
            sp->x += (xdiff < 0) ? -1 : 1;
        // else shift some fractional amount
        else
            sp->x += (xdiff / frac);
    }
    int ydiff = (sp->yf - sp->y);
    // if not at dest, increment y
    if (ydiff)
    {
        // if diff too small, shift by 1 or -1
        if (ydiff < frac)
            sp->y += (ydiff < 0) ? -1 : 1;
        // else shift some fractional amount
        else
            sp->y += (ydiff / frac);
    }

    // reflect to Sprite's associate SpriteEntry
    sp->oam->x = sp->x;
    sp->oam->y = sp->y;
}

void initOAM()
{
    for (int i = 0; i < sizeof(OAMCopy) / sizeof(SpriteEntry); i++)
        OAMCopy[i].attribute[0] = ATTR0_DISABLED;
}

void updateOAM(void)
{
    memcpy(OAM, OAMCopy, sizeof(OAMCopy));
}