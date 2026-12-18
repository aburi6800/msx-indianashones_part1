/* INDIANA SHONES C port: shared declarations.
 *
 * The structure follows the BASIC original's state machine
 * (line 310: ON GS GOSUB 5000,3000,400,3500,4000,1700,1800)
 * rather than translating line by line.  Coordinates and variable
 * meanings stay faithful to the BASIC version: positions are
 * 16x fixed point (pixel = value / 16), one game-main loop is
 * paced by a 10-frame wait, and falling objects move by scrolling
 * the name-table region (the old USR2), not by entity tracking.
 */
#ifndef SHONES_H
#define SHONES_H

/* VRAM layout for SCREEN 1 (set up by BIOS CHGMOD) */
#define VRAM_PATTERN   0x0000
#define VRAM_NAME      0x1800
#define VRAM_SPRATTR   0x1B00
#define VRAM_COLOR     0x2000
#define VRAM_SPRPAT    0x3800

enum GameState {
    GS_TITLE = 1,       /* 5000 */
    GS_ROUND_START = 2, /* 3000 */
    GS_GAME = 3,        /* 400  */
    GS_ROUND_CLEAR = 4, /* 3500 */
    GS_ALL_CLEAR = 5,   /* 4000 */
    GS_MISS = 6,        /* 1700 */
    GS_GAME_OVER = 7    /* 1800 */
};

/* Game globals, mirroring the BASIC variables.
 * Arrays are indexed by character number N:
 *   0 player, 1 knife site, 2 knife, 3-5 bats, 6 skeleton, 7 spare.
 * (BASIC DIMs 0..8; index 8 is unused.) */
struct Game {
    unsigned char gs;    /* GS: current state */
    unsigned char rd;    /* RD: round 1-5 */
    unsigned char lf;    /* LF: lives left */
    int sc;              /* SC: score */
    unsigned char tl;    /* TL: treasures left in this round */
    unsigned char bf;    /* BF: 0 player control, 1 site control */
    unsigned char sf;    /* SF: knife flying */
    unsigned char jf;    /* JF: jump frame counter */
    unsigned char js;    /* JS: jump direction (stick value) */
    unsigned char cycle; /* C: enemy update cycle 1-4 */
    unsigned char tf;    /* TF: character reached its target */
    unsigned char mc;    /* MC: knife flight counter */

    int x[9];            /* X(N)  position, 16x fixed point */
    int y[9];            /* Y(N) */
    int tx[9];           /* TX(N) target position */
    int ty[9];           /* TY(N) */
    int wx[9];           /* WX(N) velocity per game loop */
    int wy[9];           /* WY(N) */
    unsigned char f[9];  /* F(N): active/state flag */
    unsigned char col[9];/* C(N): sprite colour */
    unsigned char pat[9];/* P(N): sprite pattern base */
    unsigned char r[9];  /* R(N): animation frame 0/1 */
};

extern struct Game g;

/* DATA at 9110/9120: stick vectors (128 = 8px per loop) and jump arc */
extern const int vx_table[9]; /* index by stick value 1-8 */
extern const int vy_table[9];
extern const int jy_table[8]; /* index by JF 1-7 */

/* --- bios.asm: thin wrappers over MSX BIOS entries --- */
struct LdirvmArgs { const void *src; unsigned int vram; unsigned int len; };
struct FilvrmArgs { unsigned int vram; unsigned int len; unsigned char value; };
extern void bios_ldirvm(const struct LdirvmArgs *args) __z88dk_fastcall;
extern void bios_filvrm(const struct FilvrmArgs *args) __z88dk_fastcall;
struct WrtvrmArgs { unsigned int vram; unsigned char value; };
extern void bios_wrtvrm(const struct WrtvrmArgs *args) __z88dk_fastcall;
extern unsigned char bios_rdvrm(unsigned int vram) __z88dk_fastcall;
extern void bios_chgmod(unsigned char mode) __z88dk_fastcall;
extern void bios_chgclr(void);
extern void bios_wrtvdp(unsigned int reg_value) __z88dk_fastcall; /* reg<<8|value */
extern unsigned char bios_gtstck(unsigned char id) __z88dk_fastcall;
extern signed char bios_gttrig(unsigned char id) __z88dk_fastcall;

/* Frame counter hooked into H.TIMI (installed before the sound
 * driver, which chains to it).  Replaces BASIC TIME waits. */
extern volatile unsigned char frame_counter;
extern void frame_hook_install(void);
extern void wait_frames(unsigned char frames); /* BASIC WT + GOSUB 8300 */

/* --- screen.c --- */
extern void screen_init(void);        /* line 100 + USR1 transfers */
extern void cls(void);
extern void print_at(unsigned char x, unsigned char y, const char *str);
extern void print_char_at(unsigned char x, unsigned char y, unsigned char ch);
extern void print_num_at(unsigned char x, unsigned char y, int value,
                         unsigned char width); /* PRINT USING "###" */
extern unsigned char vpeek_at(unsigned char x, unsigned char y);
extern void common_screen(void);      /* 8000 */
extern void erase_main_screen(void);  /* 2300 */
extern void print_info(void);         /* 2400 */
extern void door_anim(unsigned char right, unsigned char open); /* 6000 */

/* --- sprite.c --- */
extern void player_put(void);              /* 150 */
extern void player_update(void);           /* 200 */
extern void other_put(unsigned char n);    /* 250 */
extern void other_update(unsigned char n); /* 270 */
extern void erase_all_sprites(void);       /* 2200 */

/* --- input / misc (game.c) --- */
extern unsigned char stick_read(void); /* input.asm, BASIC STICK encoding */
extern signed char trig_read(void);    /* -1 pressed, 0 not */
#define stick() stick_read()
#define trig() trig_read()
extern unsigned char rnd(unsigned char n); /* INT(RND(1)*n) */
extern void rng_seed(unsigned int seed);
extern void shones_walk_demo(unsigned char x1, unsigned char x2); /* 5400 */
extern void game_global_init(void); /* 5160 */
extern void game_init(void);        /* 5300 */

/* --- fall_scroll.asm: port of USR2 --- */
extern void fall_scroll(void);

/* --- sound (existing music work) --- */
extern void sounddrv_init(void);
extern void sounddrv_bgm_play(const void *data) __z88dk_fastcall;
extern void sounddrv_sfx_play(const void *data) __z88dk_fastcall;
extern void sounddrv_stop(void);
extern unsigned char sounddrv_bgm_playing(void);
extern unsigned char sounddrv_sfx_playing(void);
extern void door_se_play(void);

extern const unsigned char music_main_theme[];
extern const unsigned char music_miss[];
extern const unsigned char music_miss_a[]; /* 8610, waited */
extern const unsigned char music_miss_b[]; /* 8630, plays during fall */
extern const unsigned char music_game_over[];
extern const unsigned char music_round_start[];
extern const unsigned char music_round_clear[];
extern const unsigned char music_all_clear[];
extern const unsigned char sfx_item[];

/* Play a song and wait for it to finish (PLAY + IF PLAY(0) loop). */
extern void play_song_wait(const unsigned char *data);

#endif
