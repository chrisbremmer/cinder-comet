#ifndef AUDIO_H
#define AUDIO_H
#include <gb/gb.h>

enum {
    SONG_TITLE, SONG_GAME, SONG_FREE, SONG_HOLD, SONG_PICK,
    SONG_JACKPOT, SONG_QUEST, SONG_OVERDRIVE, SONG_DUEL, SONG_STAR, SONG_COUNT
};
enum {
    FX_MENU, FX_ACCEPT, FX_BACK, FX_SPIN, FX_STOP, FX_WILD,
    FX_SCATTER, FX_DROP, FX_MULT, FX_BONUS, FX_LOCK, FX_PICK,
    FX_COUNT, FX_WIN, FX_BIG, FX_JACKPOT, FX_VOICE, FX_UNLOCK,
    FX_MEGA, FX_INFERNO, FX_SUPERNOVA, FX_YAWN, FX_FIRE, FX_SCALE,
    FX_RELIC, FX_COUNT_MAX
};

/* Main thread only. Call init, mix, music, then tick once per frame.
 * Step is a zero-based reel index, chain depth or count-up tick. */
void audio_init(void) BANKED;
void audio_mix(uint8_t music_on, uint8_t sfx_on) BANKED;
void audio_music(uint8_t song) BANKED;
/* Copy a jukebox title into at least 16 bytes of writable RAM. */
void audio_title(uint8_t song, char *dest) BANKED;
/* Note attacks since the last jukebox update, ordered as the four APU voices. */
extern uint8_t audio_levels[4];
void audio_fx(uint8_t event, uint8_t step) BANKED;
void audio_tick(void) BANKED;

#endif
