/* Sprite layer: PUT SPRITE / attribute VPOKE equivalents.
 * Sprite attribute table at 1B00h (BASE(8) in SCREEN 1).
 *
 * Faithful quirk: BASIC PUT SPRITE stores (y-1) in the attribute
 * table, while the update routines VPOKE their computed Y as-is,
 * so a sprite shifts 1px between put and first update.  Both are
 * reproduced as written in the original (150/200, 250/270). */
#include "shones.h"

static void put_attr(unsigned char id, unsigned char y, unsigned char x,
                     unsigned char pattern, unsigned char color)
{
    unsigned char attr[4];
    struct LdirvmArgs args;
    attr[0] = y;
    attr[1] = x;
    attr[2] = pattern;
    attr[3] = color;
    args.src = attr;
    args.vram = VRAM_SPRATTR + id * 4;
    args.len = 4;
    bios_ldirvm(&args);
}

static void update_attr(unsigned char id, unsigned char y, unsigned char x,
                        unsigned char pattern)
{
    unsigned char attr[3];
    struct LdirvmArgs args;
    attr[0] = y;
    attr[1] = x;
    attr[2] = pattern;
    args.src = attr;
    args.vram = VRAM_SPRATTR + id * 4;
    args.len = 3;
    bios_ldirvm(&args);
}

/* 150 PLAYER SPRITE PUT: two overlaid sprites, colours 4 and 11 */
void player_put(void)
{
    unsigned char x = g.x[0] / 16 + 4;
    unsigned char y = g.y[0] / 16 - 1;
    unsigned char p = g.pat[0] + g.r[0] * 2;
    put_attr(0, y - 1, x, p * 4, 4);
    put_attr(1, y - 1, x, (p + 1) * 4, 11);
}

/* 200 PLAYER SPRITE UPDATE */
void player_update(void)
{
    unsigned char x = g.x[0] / 16 + 4;
    unsigned char y = g.y[0] / 16 - 1;
    unsigned char p = g.pat[0] * 4 + g.r[0] * 8;
    update_attr(0, y, x, p);
    update_attr(1, y, x, p + 4);
}

/* 250 OTHER SPRITE PUT */
void other_put(unsigned char n)
{
    put_attr(n + 1, g.y[n] / 16 - 1, g.x[n] / 16 + 4,
             g.pat[n] * 4, g.col[n]);
}

/* 270 OTHER SPRITE UPDATE */
void other_update(unsigned char n)
{
    update_attr(n + 1, g.y[n] / 16, g.x[n] / 16 + 4,
                (g.pat[n] + g.r[n]) * 4);
}

/* 2200 ALL SPRITE ERASE: PUT SPRITE I,(0,192),0,0 for all 32 */
void erase_all_sprites(void)
{
    unsigned char i;
    for (i = 0; i < 32; i++) {
        put_attr(i, 192 - 1, 0, 0, 0);
    }
}
