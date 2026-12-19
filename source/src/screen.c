/* Screen layer: SCREEN 1 name-table writes replacing BASIC
 * LOCATE/PRINT/VPOKE, plus the common screen (8000), info line
 * (2400) and door animation (6000). */
#include "shones.h"

extern const unsigned char pattern_data[];
extern const unsigned char color_data[];
extern const unsigned char sprite_data[];

/* System variables for CHGCLR / VDP register shadows */
#define FORCLR (*(volatile unsigned char *)0xF3E9)
#define BAKCLR (*(volatile unsigned char *)0xF3EA)
#define BDRCLR (*(volatile unsigned char *)0xF3EB)
#define RG1SAV (*(volatile unsigned char *)0xF3E0)

static void ldirvm(const void *src, unsigned int vram, unsigned int len)
{
    struct LdirvmArgs args;
    args.src = src;
    args.vram = vram;
    args.len = len;
    bios_ldirvm(&args);
}

static void filvrm(unsigned int vram, unsigned int len, unsigned char value)
{
    struct FilvrmArgs args;
    args.vram = vram;
    args.len = len;
    args.value = value;
    bios_filvrm(&args);
}

/* Line 100: SCREEN 1,2,0: WIDTH 32: COLOR 15,1,1: KEY OFF
 * then USR1's transfers (pattern/colour x3 banks, sprite patterns). */
void screen_init(void)
{
    /* CLIKSW (F3DBh): turn the keyboard click off, otherwise the
     * BIOS interrupt beeps on every key press during the game. */
    *(unsigned char *)0xF3DB = 0;
    /* The BASIC original says SCREEN 1, but the data layout is
     * Graphic 2: pattern/colour tables in three banks (USR1
     * transfers each block to 0000/0800/1000 and 2000/2800/3000),
     * with per-row colours.  So set the VDP to Graphic 2 mode
     * (M3 in R0) while keeping the 32x24 name table
     * that LOCATE/PRINT/VPOKE operate on.
     * R1: 16K VRAM, display+interrupt on, 16x16 sprites. */
    bios_wrtvdp((0 << 8) | 0x02); /* M3 */
    bios_wrtvdp((1 << 8) | 0xA2); /* display off during setup */
    bios_wrtvdp((2 << 8) | 0x06); /* name table 1800h */
    bios_wrtvdp((3 << 8) | 0xFF); /* colour table 2000h + bank mask */
    bios_wrtvdp((4 << 8) | 0x03); /* pattern generator 0000h + mask */
    bios_wrtvdp((5 << 8) | 0x36); /* sprite attributes 1B00h */
    bios_wrtvdp((6 << 8) | 0x07); /* sprite patterns 3800h */
    bios_wrtvdp((7 << 8) | 0xF1); /* fg 15, bg 1 */
    FORCLR = 15;
    BAKCLR = 1;
    BDRCLR = 1;

    ldirvm(pattern_data, 0x0000, 0x800);
    ldirvm(pattern_data, 0x0800, 0x800);
    ldirvm(pattern_data, 0x1000, 0x800);
    ldirvm(color_data, 0x2000, 0x800);
    ldirvm(color_data, 0x2800, 0x800);
    ldirvm(color_data, 0x3000, 0x800);
    ldirvm(sprite_data, VRAM_SPRPAT, 0x260);

    cls();
    erase_all_sprites();
    RG1SAV = 0xE2;
    bios_wrtvdp((1 << 8) | 0xE2); /* display on */
}

void cls(void)
{
    filvrm(VRAM_NAME, 32 * 24, ' ');
}

static unsigned int name_addr(unsigned char x, unsigned char y)
{
    return VRAM_NAME + y * 32 + x;
}

void print_at(unsigned char x, unsigned char y, const char *str)
{
    unsigned int len = 0;
    while (str[len]) {
        len++;
    }
    if (len) {
        ldirvm(str, name_addr(x, y), len);
    }
}

void print_char_at(unsigned char x, unsigned char y, unsigned char ch)
{
    struct WrtvrmArgs args;
    args.vram = name_addr(x, y);
    args.value = ch;
    bios_wrtvrm(&args);
}

unsigned char vpeek_at(unsigned char x, unsigned char y)
{
    return bios_rdvrm(name_addr(x, y));
}

/* PRINT USING "#####" / "##": right-aligned, space padded. */
void print_num_at(unsigned char x, unsigned char y, int value,
                  unsigned char width)
{
    char buf[8];
    unsigned char i = width;
    unsigned char neg = 0;
    if (value < 0) {
        neg = 1;
        value = -value;
    }
    buf[width] = 0;
    while (i > 0) {
        i--;
        if (value > 0 || i == width - 1) {
            buf[i] = '0' + (value % 10);
            value /= 10;
        } else if (neg) {
            buf[i] = '-';
            neg = 0;
        } else {
            buf[i] = ' ';
        }
    }
    print_at(x, y, buf);
}

/* 8000 COMMON SCREEN MAKE.  Rows not listed stay blank (CLS). */
void common_screen(void)
{
    print_at(0, 0, "faaf                        aafa");
    if (g.gs > 1 && g.gs < 7) {
        print_at(4, 0, "babfaaabaaaaafbfaafaaaab");
    }
    print_at(0, 1, "aafd                        ceba");
    print_at(0, 2, "bff                          aaf");
    print_at(0, 3, "fac                          daf");
    print_at(0, 4, "ad                            fa");
    print_at(0, 5, "a d                           ca");
    print_at(0, 6, "a                            e a");
    print_at(0, 7, "d                              e");
    print_at(0, 8, " d                            e ");
    print_at(0, 9, "b");
    print_at(0, 10, "f                              b");
    print_at(0, 11, "bd                            bf");
    print_at(0, 12, "d                             eb");
    print_at(31, 13, "e");
    print_at(0, 20, "gggggggggggggggggggggggggggggggg");
    print_at(0, 22, " SCORE        ROUND      LEFT");
    print_info();
    if (g.gs != 1) {
        print_at(0, 15, "hh");
        print_at(0, 16, "hhh");
        print_at(0, 17, "ooh");
        print_at(0, 18, "  h");
        print_at(0, 19, "  h");
    }
    if (g.gs == 5) {
        return;
    }
    print_at(29, 15, " hh");
    print_at(29, 16, "hhh");
    print_at(29, 17, "hoo");
    print_at(29, 18, "hof");
    print_at(29, 19, "hfo");
}

/* 2300 MAIN SCREEN ERASE: rows 1-19, columns 4-27 */
void erase_main_screen(void)
{
    unsigned char y;
    for (y = 1; y <= 19; y++) {
        filvrm(name_addr(4, y), 24, ' ');
    }
}

/* 2400 PRINT INFO */
void print_info(void)
{
    print_num_at(7, 22, g.sc, 5);
    print_num_at(19, 22, g.rd, 1);
    print_num_at(29, 22, g.lf, 1);
    if (g.gs == 3) {
        print_num_at(14, 0, g.tl, 2);
    }
}

/* 6000 DOOR ANIM: right=0 left door (x=0), 1 right door (x=30);
 * open=1 opens (6050), 0 closes (6060).
 *
 * The BASIC print sub falls through: GOSUB 6110 prints all three
 * rows (of/fo/oo at rows 17/18/19), GOSUB 6120 prints fo/oo and
 * erases row 19, GOSUB 6130 prints oo and erases row 18.  So the
 * door grows downward from row 17 when closing and shrinks upward
 * when opening; it does not slide as a 3-row block. */
static void door_step(unsigned char x, unsigned char y)
{
    if (y == 2) {
        print_at(x, 17, "of");
    }
    if (y >= 1) {
        print_at(x, 18 - (y == 1), "fo");
    }
    print_at(x, 19 - (2 - y), "oo");
    if (y < 2) {
        print_at(x, 18 + y, "  ");
    }
    door_se_play();
}

void door_anim(unsigned char right, unsigned char open)
{
    unsigned char x = right ? 30 : 0;
    if (open) {
        door_step(x, 2);
        door_step(x, 1);
        door_step(x, 0);
    } else {
        door_step(x, 0);
        door_step(x, 1);
        door_step(x, 2);
    }
}
