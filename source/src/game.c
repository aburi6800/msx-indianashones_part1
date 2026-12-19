/* INDIANA SHONES C port: state machine skeleton.
 *
 * Main loop mirrors BASIC 300-320 (ON GS GOSUB ... / GOTO 300).
 * All states are ported from the BASIC original.
 */
#include "shones.h"

struct Game g;

/* 9110: VX/VY by stick value 1-8 (128 = 8px per game loop) */
const int vx_table[9] = {0, 0, 128, 128, 128, 0, -128, -128, -128};
const int vy_table[9] = {0, -128, -128, 0, 128, 128, 128, 0, -128};
/* 9120: JY jump arc by JF 1-7 */
const int jy_table[8] = {0, 192, 128, 64, 0, -64, -128, -192};

void wait_frames(unsigned char frames)
{
    unsigned char start = frame_counter;
    while ((unsigned char)(frame_counter - start) < frames) {
    }
}

/* Small LCG; gameplay only needs INT(RND(1)*n) probabilities. */
static unsigned int rng_state = 0xACE1;

void rng_seed(unsigned int seed)
{
    rng_state = seed ? seed : 0xACE1;
}

unsigned char rnd(unsigned char n)
{
    rng_state = rng_state * 25173 + 13849;
    return (unsigned char)(((rng_state >> 8) & 0xFF) % n);
}

void play_song_wait(const unsigned char *data)
{
    sounddrv_bgm_play(data);
    while (sounddrv_bgm_playing()) {
    }
}

/* 5400 SHONES MOVE (DEMO) */
void shones_walk_demo(unsigned char x1, unsigned char x2)
{
    unsigned char i;
    for (i = x1; i <= x2; i++) {
        g.x[0] = i * 128;
        g.r[0] ^= 1;
        player_update();
        wait_frames(10);
    }
}

/* 5160 GAME GLOBAL INIT */
void game_global_init(void)
{
    erase_all_sprites();
    g.rd = 1;
    g.lf = 2;
    g.sc = 100;
    g.tl = 0;
    g.gs = GS_ROUND_START;
}

/* 5300 GAME INIT */
void game_init(void)
{
    unsigned char i;
    g.cycle = 1;
    g.sf = 0;
    g.bf = 0;
    g.jf = 0;
    g.js = 0;
    g.tf = 0;
    if (g.tl == 0) {
        g.tl = g.rd * 3 + 2;
    }
    for (i = 0; i <= 8; i++) {
        g.f[i] = 0;
        g.y[i] = 192 * 16;
        other_update(i);
    }
    g.x[0] = 15 * 128;
    g.y[0] = 18 * 128;
    g.pat[0] = 0;
    g.f[0] = 1;
    player_put();
    g.x[1] = 15 * 128;
    g.y[1] = 10 * 128;
    g.pat[1] = 10;
    g.f[1] = 1;
    g.col[1] = 14;
    other_put(1);
}

/* 5000 TITLE (ported in full) */
static void state_title(void)
{
    static const unsigned char star_x[5] = {5, 8, 21, 26, 27};
    static const unsigned char star_y[5] = {3, 1, 2, 1, 3};
    unsigned char star_f[5];
    unsigned char i, n;
    unsigned int loops = 0;

    cls();
    common_screen();
    for (i = 0; i <= 6; i++) {
        print_char_at(11 + i, 2, 161 + i);
        print_char_at(11 + i, 3, 193 + i);
        print_char_at(15 + i, 4, 168 + i);
        print_char_at(15 + i, 5, 200 + i);
    }
    for (i = 0; i <= 15; i++) {
        print_char_at(8 + i, 7, 175 + i);
    }
    print_at(5, 16, "[ABURI GAMES 2023,2026");
    print_at(7, 18, "ALL RIGHTS RESERVED");
    g.x[0] = 256;
    g.y[0] = 2304;
    g.f[0] = 1;
    g.pat[0] = 0;
    g.r[0] = 1;
    player_put();

    play_song_wait(music_main_theme);
    print_at(11, 12, "PUSH BUTTON");

    for (i = 0; i < 5; i++) {
        star_f[i] = rnd(2);
    }
    n = 0;
    do {
        wait_frames(10);
        loops++;
        if (rnd(8) == 0) {
            star_f[n] ^= 1;
            print_char_at(star_x[n], star_y[n], star_f[n] ? 'm' : ' ');
        }
        n = (n + 1) % 5;
    } while (trig() == 0);
    rng_seed(frame_counter * 257 + loops);

    for (i = 12; i <= 18; i++) {
        /* widened from BASIC 5140 (col 7, 19 chars) to cover the
         * longer 2023,2026 copyright line */
        print_at(5, i, "                      ");
    }
    shones_walk_demo(3, 26);
    door_anim(1, 1); /* right door open (6030) */
    shones_walk_demo(26, 30);
    g.y[0] = 3200;
    player_put();
    game_global_init();
}

/* 3000 ROUND START (ported in full) */
static void state_round_start(void)
{
    cls();
    common_screen();
    g.x[0] = 1 * 8 * 16;
    g.y[0] = 2304;
    g.f[0] = 1;
    g.pat[0] = 0;
    g.r[0] = 1;
    player_put();
    g.pat[0] = 0;
    shones_walk_demo(1, 15);
    g.x[1] = g.x[0];
    g.y[1] = g.y[0] - 384;
    g.col[1] = 15;
    g.pat[1] = 18;
    other_put(1);
    g.pat[0] = 4;
    player_update();
    door_anim(0, 0); /* left door close (6020) */
    g.y[1] = 3200;
    other_update(1);
    g.pat[0] = 0;
    player_update();
    game_init();
    print_at(9, 8, "ROUND ");
    print_num_at(15, 8, g.rd, 1);
    print_at(16, 8, " START");
    g.x[3] = 12 * 8 * 16;
    g.y[3] = (11 * 8 + 4) * 16;
    g.col[3] = 5;
    g.pat[3] = 12;
    other_put(3);
    print_at(15, 12, "= ");
    print_num_at(17, 12, g.tl, 2);
    play_song_wait(music_round_start);
    g.y[3] = 3200;
    other_update(3);
    erase_main_screen();
    g.gs = GS_GAME;
    print_info();
}

/* --- game main helpers (2000/2100 character movement) --- */

/* BASIC INT() floors toward negative infinity; C / truncates. */
static int floor_div(long a, int b)
{
    long q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) {
        q--;
    }
    return (int)q;
}

static int iabs(int v)
{
    return v < 0 ? -v : v;
}

/* 2000 CHARACTER MOVE INIT SUB: set character n at (x,y) moving
 * toward (tx,ty) with velocity magnitude vel (fixed point;
 * BASIC SP=1 was 128, SP=2 was 256). */
static void char_move_init(unsigned char n, int x, int y,
                           int tx, int ty, int vel)
{
    int dx, dy, a;
    g.x[n] = x;
    g.y[n] = y;
    g.tx[n] = tx;
    g.ty[n] = ty;
    dx = tx - x;
    dy = ty - y;
    if (dx + dy == 0) {
        g.wx[n] = 1;
        g.wy[n] = 1;
    }
    a = iabs(dx) > iabs(dy) ? iabs(dx) : iabs(dy);
    if (a == 0) {
        return; /* BASIC would divide by zero; keep WX/WY=1 */
    }
    g.wx[n] = floor_div((long)dx * vel, a);
    g.wy[n] = floor_div((long)dy * vel, a);
}

/* 2100 CHARACTER MOVE SUB */
static void char_move(unsigned char n)
{
    g.x[n] += g.wx[n];
    g.y[n] += g.wy[n];
    if (g.y[n] < 0) {
        g.y[n] = 0;
    }
    other_update(n);
    g.tf = (iabs(g.x[n] - g.tx[n]) < 256 &&
            iabs(g.y[n] - g.ty[n]) < 256) ? 1 : 0;
}

/* 500 PLAYER CONTROL */
static void player_control(void)
{
    unsigned char s;
    if (g.jf) {
        g.y[0] += jy_table[g.jf];
        g.jf--;
        s = g.js;
    } else {
        if (g.tl == 0) {
            g.gs = GS_ROUND_CLEAR;
            return;
        }
        if (trig() != 0 && g.bf == 0 && g.jf == 0) {
            g.bf = 1;
            return;
        }
        s = stick();
        if (s == 8 || s == 1 || s == 2) {
            g.jf = 7;
            g.js = s;
            return;
        }
        if (s == 0) {
            g.r[0] = 1;
            player_update();
            return;
        }
    }
    g.x[0] += vx_table[s];
    if (g.x[0] < 512 || g.x[0] > 3320) {
        g.x[0] -= vx_table[s];
    }
    if ((s == 6 || s == 7 || s == 8) && g.pat[0] != 4) {
        g.pat[0] = 4;
        g.r[0] = 0;
    } else if ((s == 2 || s == 3 || s == 4) && g.pat[0] != 0) {
        g.pat[0] = 0;
        g.r[0] = 0;
    } else {
        g.r[0] ^= 1;
    }
    player_update();
}

/* 700 KNIFE INIT */
static void knife_init(void)
{
    g.bf = 0;
    g.sf = 1;
    g.mc = 0;
    char_move_init(2, g.x[0], g.y[0], g.x[1], g.y[1], 128); /* half velocity, second substep mid-wait */
    g.pat[2] = 11;
    g.f[2] = 1;
    g.r[2] = 0;
    g.col[2] = 15;
    other_put(2);
}

/* 600 SITE CONTROL */
static void site_control(void)
{
    unsigned char s;
    if (trig() == 0 && g.sf == 0) {
        knife_init();
        return;
    }
    s = stick();
    g.x[1] += vx_table[s];
    g.y[1] += vy_table[s];
    if (g.x[1] < 512 || g.x[1] > 3320) {
        g.x[1] -= vx_table[s];
    }
    if (g.y[1] < 15 || g.y[1] > 1664) {
        g.y[1] -= vy_table[s];
    }
    if (s > 0) {
        other_update(1);
    }
}

/* 850 knife hit on bat i */
static void knife_hit(unsigned char i)
{
    g.sc += g.mc * 10;
    print_info();
    if (g.tl > 0) {
        g.tl--;
    }
    sounddrv_sfx_play(sfx_item);
    g.f[i] = 0;
    g.y[i] = 3200;
    other_update(i);
}

/* 800 KNIFE MOVE (movement only; hit resolution is in the
 * collision phase of state_game, against displayed positions) */
static void knife_move(void)
{
    g.mc++;
    char_move(2);
}

/* Knife arrival: resolve hits against the bats as displayed. */
static void knife_resolve(void)
{
    unsigned char i;
    int x, y;
    g.sf = 0;
    x = g.x[1] / 16;
    y = g.y[1] / 16;
    /* Hit box from the actual sprite graphics (2026-12-17):
     * knife pattern occupies x+4..x+10, y+2..y+14 of its sprite;
     * bat pattern occupies x..x+15, y+3..y+9.  Overlap of those
     * boxes, expanded by 2px, replaces BASIC's 40x40 centre box
     * (too wide, vertically offset by the -4 in line 820).
     * Bats are characters 4-6; BASIC looped I=3..5 and could
     * never hit bat 6. */
    for (i = 4; i <= 6; i++) {
        int bx = g.x[i] / 16;
        int by = g.y[i] / 16;
        if (g.f[i] && x + 12 >= bx && x + 2 <= bx + 15 &&
            y + 16 >= by + 3 && y <= by + 9) {
            knife_hit(i);
        }
    }
    if (g.sc == 0) {
        g.gs = GS_MISS;
    } else {
        g.sc -= 10;
        print_info();
    }
    g.y[2] = 3200;
    other_update(2);
}

/* 1100 BAT */
static void bat_move(unsigned char n)
{
    if (g.f[n] == 0) {
        if (rnd(3) != 0) {
            return;
        }
        char_move_init(n, (rnd(22) + 4) * 128, 1,
                       (rnd(22) + 4) * 128,
                       (rnd(3 + g.rd * 2) + 2) * 128, 64);
        g.f[n] = 1;
        g.pat[n] = 12;
        g.r[n] = 0;
        g.col[n] = 5;
        other_put(n);
        return;
    }
    if (g.f[n] == 1) {
        g.r[n] ^= 1;
        char_move(n);
        if (!g.tf) {
            /* 1160 droppings */
            if (g.rd > 1 && rnd(100) < (g.rd - 1) * 3) {
                print_char_at(g.x[n] / 128 + 1, g.y[n] / 128 + 1, 'n');
            }
            return;
        }
        /* 1200 reached target: wander or dive at the player */
        if (rnd(50) < g.rd * 2) {
            char_move_init(n, g.x[n], g.y[n], g.x[0], g.y[0] + 128, 128);
            g.f[n] = 2;
        } else {
            char_move_init(n, g.x[n], g.y[n], (rnd(22) + 4) * 128,
                           rnd(3 + g.rd * 2) * 128, 64);
        }
        return;
    }
    /* F=2: diving */
    char_move(n);
    if (!g.tf) {
        if (g.rd == 5 && g.rd > 1 && rnd(100) < (g.rd - 1) * 3) {
            print_char_at(g.x[n] / 128 + 1, g.y[n] / 128 + 1, 'n');
        }
        return;
    }
    char_move_init(n, g.x[n], g.y[n], g.x[n], (rnd(3) + 2) * 128, 64);
    g.f[n] = 1;
}

/* 1500 SKELETON */
static void skeleton_move(unsigned char n)
{
    if (!g.f[n]) {
        /* BASIC 1520 was RD<3.  Balance change 2026-12-17:
         * skeletons in round 3 (accent) and 5 (with rocks),
         * but not round 4 (rocks only, was too hard). */
        if ((g.rd != 3 && g.rd != 5) || rnd(5) != 0) {
            return;
        }
        g.f[n] = 1;
        g.col[n] = 14;
        g.r[n] = 0;
        if (g.x[0] > 2048) {
            g.pat[n] = 14;
            char_move_init(n, 128, 2304, 3584, 2304, 128);
        } else {
            g.pat[n] = 16;
            char_move_init(n, 3584, 2304, 128, 2304, 128);
        }
        other_put(n);
        return;
    }
    g.r[n] ^= 1;
    char_move(n);
    if (g.tf) {
        g.f[n] = 0;
        g.y[n] = 3200;
        other_put(n);
    }
}

/* 1000 ENEMY MOVE: two characters per game loop, cycling 1-4.
 * Bats move at half velocity but take a second substep halfway
 * through the loop wait (see state_game), so their speed is
 * unchanged and the motion is smoother.  Droppings and the wing
 * animation still happen once per loop, in bat_move. */
static unsigned char moved_bats[2];
static unsigned char moved_bat_count;

static void enemy_move(void)
{
    unsigned char i;
    moved_bat_count = 0;
    for (i = 0; i < 2; i++) {
        unsigned char n = g.cycle + 3;
        if (g.cycle == 4) {
            skeleton_move(n);
        } else {
            if (g.f[n] != 0) {
                moved_bats[moved_bat_count++] = n;
            }
            bat_move(n);
        }
        g.cycle = g.cycle % 4 + 1;
    }
}

/* Second bat substep: plain movement, no droppings/animation. */
static void enemy_move_second(void)
{
    unsigned char i;
    for (i = 0; i < moved_bat_count; i++) {
        if (g.f[moved_bats[i]] != 0) {
            char_move(moved_bats[i]);
        }
    }
}

/* 1600 ROCK */
static void rock_drop(void)
{
    unsigned char x;
    if (g.rd < 4 || rnd(100) > (g.rd / 2) * 5) {
        return;
    }
    x = rnd(22) + 5;
    print_at(x, 1, "ij");
    print_at(x, 2, "kl");
}

/* 400 GAME MAIN: one iteration per call.
 *
 * Order changed from the BASIC original at Iwai's request
 * (2026-12-17): display, then collision, then movement.
 * BASIC moved first and checked collision afterwards, so hits
 * were judged on positions the player had not seen yet. */
static void state_game(void)
{
    unsigned char i;
    int x, y;

    /* --- display: refresh every sprite at its current position --- */
    player_update();
    for (i = 1; i <= 7; i++) {
        other_update(i);
    }

    /* --- collision, against the positions just displayed --- */
    /* 420 falling-object collision via the name table */
    x = g.x[0] / 128 + 1;
    y = g.y[0] / 128;
    if (vpeek_at(x, y) != ' ' || vpeek_at(x, y - 1) != ' ') {
        g.gs = GS_MISS;
        return;
    }
    /* 430 enemy collision, as overlap of boxes shrunk ~2px
     * inside the sprite graphics (2026-12-19, Iwai: jumping
     * over a skeleton still counted as a hit when the sprites
     * visibly did not touch): player x+4..x+11, y+2..y+13;
     * bat x+2..x+13, y+4..y+8; skeleton x+4..x+10, y+3..y+14. */
    x = g.x[0] / 16;
    y = g.y[0] / 16;
    for (i = 4; i <= 7; i++) {
        int ex, ey, ex1, ey0, ey1;
        if (!g.f[i]) {
            continue;
        }
        ex = g.x[i] / 16;
        ey = g.y[i] / 16;
        if (i == 7) { /* skeleton */
            ex += 4;
            ex1 = ex + 6;
            ey0 = ey + 3;
            ey1 = ey + 14;
        } else { /* bat */
            ex += 2;
            ex1 = ex + 11;
            ey0 = ey + 4;
            ey1 = ey + 8;
        }
        if (x + 11 >= ex && x + 4 <= ex1 &&
            y + 13 >= ey0 && y + 2 <= ey1) {
            g.gs = GS_MISS;
        }
    }
    /* knife arrival hit */
    if (g.sf && g.mc > 0 &&
        iabs(g.x[2] - g.tx[2]) < 256 && iabs(g.y[2] - g.ty[2]) < 256) {
        knife_resolve();
    }

    /* --- movement --- */
    if (g.bf) {
        site_control();
    } else {
        player_control();
    }
    if (g.sf) {
        knife_move();
    }
    enemy_move();
    rock_drop();
    fall_scroll(); /* USR2 */
    wait_frames(5);
    enemy_move_second(); /* bat half-step, same overall speed */
    if (g.sf) {
        char_move(2); /* knife half-step, same overall speed */
    }
    wait_frames(5);
}

/* 3500 ROUND CLEAR */
static void state_round_clear(void)
{
    unsigned char n;
    for (n = 1; n <= 7; n++) {
        g.y[n] = 3200;
        g.x[n] = 128;
        other_update(n);
    }
    erase_main_screen();
    door_anim(1, 1); /* right door open (6030) */
    g.pat[0] = 0;
    shones_walk_demo(g.x[0] / 128, 29);
    print_at(9, 8, "ROUND ");
    print_num_at(15, 8, g.rd, 1);
    print_at(16, 8, " CLEAR");
    print_at(10, 10, "BONUS ");
    print_num_at(16, 10, g.rd * 100, 5);
    play_song_wait(music_round_clear);
    g.sc += g.rd * 100;
    if (g.rd == 5) {
        g.gs = GS_ALL_CLEAR;
    } else {
        g.rd++;
        g.gs = GS_ROUND_START;
    }
}

/* 4000 ALL ROUND CLEAR */
static void state_all_clear(void)
{
    cls();
    common_screen();
    print_at(13, 17, "  ");
    print_char_at(15, 17, 130);
    print_char_at(16, 17, 131);
    print_char_at(17, 17, 132);
    print_at(13, 18, " ");
    print_char_at(14, 18, 131);
    print_char_at(15, 18, 132);
    print_char_at(16, 18, 131);
    print_char_at(17, 18, 129);
    print_char_at(18, 18, 131);
    print_char_at(13, 19, 131);
    print_char_at(14, 19, 129);
    print_char_at(15, 19, 131);
    print_char_at(16, 19, 131);
    print_char_at(17, 19, 131);
    print_char_at(18, 19, 132);
    print_char_at(19, 19, 129);
    g.x[0] = 256;
    g.y[0] = 2304;
    g.f[0] = 1;
    g.pat[0] = 0;
    g.r[0] = 1;
    player_put();
    shones_walk_demo(1, 12);
    print_at(8, 5, "CONGRATULATIONS!!");
    print_at(4, 8, "YOU'VE GOT THE TREASURE!");
    print_at(11, 12, "BONUS ");
    print_num_at(17, 12, (g.lf + 1) * 1000, 4);
    g.sc += (g.lf + 1) * 1000;
    print_info();
    play_song_wait(music_all_clear);
    g.gs = GS_TITLE;
}

/* 1700 MISS */
static void state_miss(void)
{
    if (g.tl == 0) {
        g.gs = GS_GAME;
        return;
    }
    play_song_wait(music_miss_a);      /* 8610, waited (8620) */
    sounddrv_bgm_play(music_miss_b);   /* 8630, plays during fall */
    g.jf = 7;
    g.pat[0] = 8;
    g.r[0] = 0;
    player_put();
    do {
        /* Half the BASIC movement per step: in C the loop runs
         * faster than BASIC did, so the fall finished before the
         * miss music.  JF still counts down one per step, so the
         * up-to-down turning point timing is unchanged. */
        g.y[0] += jy_table[g.jf] / 2;
        player_update();
        if (g.jf > 1) {
            g.jf--;
        }
        wait_frames(4);
    } while (g.y[0] < 3072);
    wait_frames(30); /* ~0.5s pause before the next state */
    if (g.lf == 0) {
        g.gs = GS_GAME_OVER;
        return;
    }
    g.lf--;
    if (g.sc == 0) {
        g.sc = 100;
    }
    g.gs = GS_GAME;
    print_info();
    erase_all_sprites();
    erase_main_screen();
    game_init();
}

/* 1800 GAME OVER */
static void state_game_over(void)
{
    erase_all_sprites();
    erase_main_screen();
    print_at(11, 9, "GAME OVER");
    play_song_wait(music_game_over);
    g.gs = GS_TITLE;
}

int main(void)
{
    frame_hook_install();
    sounddrv_init();
    screen_init();
    g.gs = GS_TITLE;
    g.sc = 0;
    g.rd = 1;
    g.lf = 2;

    for (;;) {
        switch (g.gs) {
        case GS_TITLE:       state_title();       break;
        case GS_ROUND_START: state_round_start(); break;
        case GS_GAME:        state_game();        break;
        case GS_ROUND_CLEAR: state_round_clear(); break;
        case GS_ALL_CLEAR:   state_all_clear();   break;
        case GS_MISS:        state_miss();        break;
        case GS_GAME_OVER:   state_game_over();   break;
        default:             g.gs = GS_TITLE;     break;
        }
    }
    return 0;
}
