/* Demo: play every INDIANA SHONES song, converted from the BASIC PLAY
 * statements by tools/mml2psgdrv.py, through aburi6800's
 * msx-PSGSoundDriver.  This is the music-data check for the planned
 * C rewrite of the game. */
#include <stdio.h>

extern void sounddrv_init(void);
extern void sounddrv_bgm_play(const void *data) __z88dk_fastcall;
extern void sounddrv_sfx_play(const void *data) __z88dk_fastcall;
extern unsigned char sounddrv_bgm_playing(void);
extern unsigned char sounddrv_sfx_playing(void);
extern void door_se_play(void);

extern const unsigned char music_main_theme[];
extern const unsigned char music_miss[];
extern const unsigned char music_game_over[];
extern const unsigned char music_round_start[];
extern const unsigned char music_round_clear[];
extern const unsigned char music_all_clear[];
extern const unsigned char sfx_item[];

static void wait_gap(void)
{
    /* Roughly 0.9s busy wait (measured in openMSX); only for separating songs in this demo.
     * (Reading JIFFY at 0xFC9E did not work as expected under C-BIOS.) */
    volatile unsigned int i;
    for (i = 0; i < 30000; i++) {
    }
}

static void play_song(const char *title, const unsigned char *data)
{
    printf("%s\n", title);
    sounddrv_bgm_play(data);
    while (sounddrv_bgm_playing()) {
        /* wait for the song to finish (PLAY(0) equivalent) */
    }
    wait_gap();
}

int main(void)
{
    printf("INDIANA SHONES MUSIC DEMO\n");
    printf("MML -> PSGSoundDriver\n\n");

    sounddrv_init();

    play_song("MAIN THEME", music_main_theme);
    play_song("MISS", music_miss);
    play_song("GAME OVER", music_game_over);
    play_song("ROUND START", music_round_start);
    play_song("ROUND CLEAR", music_round_clear);
    play_song("ALL CLEAR", music_all_clear);

    printf("ITEM SE\n");
    sounddrv_sfx_play(sfx_item);
    while (sounddrv_sfx_playing()) {
    }

    printf("DOOR SE\n");
    door_se_play();

    printf("done.\n");
    for (;;) {
    }
    return 0;
}
