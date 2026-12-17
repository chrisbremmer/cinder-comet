#pragma bank 3
#include "audio.h"

/* The five notes of the train whistle, E B D B G, recur in the lead,
 * the brake chords and the winning cadence. Each row is one measure.
 * An empty step lets the previous note decay. e() marks a quiet echo. */
enum {
    C2=1,Cs2,D2,Eb2,E2,F2,Fs2,G2,Ab2,A2,Bb2,B2,
    C3,Cs3,D3,Eb3,E3,F3,Fs3,G3,Ab3,A3,Bb3,B3,
    C4,Cs4,D4,Eb4,E4,F4,Fs4,G4,Ab4,A4,Bb4,B4,
    C5,Cs5,D5,Eb5,E5,F5,Fs5,G5,Ab5,A5,Bb5,B5,
    C6,Cs6,D6,Eb6,E6,F6,Fs6,G6,Ab6,A6,Bb6,B6,C7
};
#define e(n) ((n)+128)
#define _ 0
/* round(2048 - 131072 / f). Wave plays an octave below pulse. */
static const uint16_t pitch[] = {
    0,
    44,157,263,363,457,547,631,711,786,856,923,986,
    1046,1102,1155,1205,1253,1297,1339,1379,1417,1452,1486,1517,
    1547,1575,1602,1627,1650,1673,1694,1714,1732,1750,1767,1783,
    1798,1812,1825,1837,1849,1860,1871,1881,1890,1899,1907,1915,
    1923,1930,1936,1943,1949,1954,1959,1964,1969,1974,1978,1982,
    1985
};
/* Rounded upright bass, a little second harmonic for small speakers. */
static const uint8_t bass_wave[16] = {
    0x8a,0xce,0xff,0xfe,0xdc,0xba,0x99,0x88,
    0x77,0x66,0x54,0x32,0x10,0x00,0x13,0x57
};

enum { Em, Cmaj, Gmaj, Dsus, Am, Bdom, Amaj, Bm, Fmaj, Emaj, Gdom, Fsm, Db, Eb, Dmaj };
/* 1,2,3 bass keys (before wave octave shift), 4..8 upper chord tones */
static const uint8_t chord[][9] = {
    {_,E3,B3,E4, G3,B3,D4,E4,Fs4},
    {_,C3,G3,C4, G3,B3,D4,E4,G4},
    {_,G3,D4,G4, B3,D4,E4,G4,A4},
    {_,D3,A3,D4, A3,D4,E4,G4,A4},
    {_,A3,E4,A4, A3,C4,E4,G4,B4},
    {_,B3,Fs4,B4, A3,B3,Eb4,Fs4,A4},
    {_,A3,E4,A4, A3,Cs4,E4,G4,B4},
    {_,B3,Fs4,B4, B3,D4,Fs4,A4,B4},
    {_,F3,C4,F4, A3,C4,E4,F4,A4},
    {_,E3,B3,E4, Ab3,B3,E4,Fs4,B4},
    {_,G3,D4,G4, B3,D4,F4,G4,A4},
    {_,Fs3,Cs4,Fs4, A3,Cs4,E4,Fs4,A4},
    {_,Cs3,Ab3,Cs4, Ab3,B3,Cs4,E4,Ab4},
    {_,Eb3,Bb3,Eb4, G3,Bb3,D4,Eb4,G4},
    {_,D3,A3,D4, A3,D4,Fs4,A4,B4}
};

typedef struct { uint8_t harmony, melody[16]; } Bar;
typedef struct { uint8_t bass[16], keys[16], drums[16]; } Groove;
typedef struct {
    const Bar *bars;
    uint8_t length, steps, duration, swing, duty, envelope;
} Song;

/* Steam at the platform. The first whistle is answered from a distance. */
static const Bar title[] = {
    {Em,   {E4,_,_,B4, D5,_,B4,_, G4,_,_,_, e(G4),_,_,Fs4}},
    {Cmaj, {E4,_,_,_, _,_,G4,_, B4,_,_,_, e(B4),_,A4,_}},
    {Gmaj, {G4,_,_,D5, B4,_,A4,_, G4,_,_,_, _,_,A4,B4}},
    {Dsus, {A4,_,_,_, e(A4),_,_,_, D4,_,_,_, E4,_,Fs4,_}},
    {Em,   {G4,_,_,B4, D5,_,B4,_, E5,_,_,_, e(E5),_,D5,_}},
    {Amaj, {Cs5,_,_,_, B4,_,A4,_, E4,_,_,_, _,_,Fs4,G4}},
    {Cmaj, {B4,_,_,_, A4,_,_,_, G4,_,E4,_, D4,_,E4,_}},
    {Bdom, {Fs4,_,_,_, _,_,e(Fs4),_, _,_,_,_, B3,_,D4,Eb4}}
};

/* Night freight. Loose shuffle, then a quieter bridge. */
static const Bar game[] = {
    {Em,   {_,_,_,_, B4,_,_,A4, G4,_,_,_, e(G4),_,_,_}},
    {Am,   {_,_,E4,_, _,_,G4,_, A4,_,_,_, _,_,B4,_}},
    {Cmaj, {G4,_,_,_, _,_,e(G4),_, _,_,E4,_, D4,_,_,_}},
    {Bdom, {_,_,_,_, _,_,_,_, Fs4,_,_,_, _,_,D4,Eb4}},
    {Em,   {E4,_,_,B4, D5,_,B4,_, G4,_,_,_, _,_,_,_}},
    {Am,   {_,_,e(G4),_, E4,_,_,_, _,_,A4,_, B4,_,A4,_}},
    {Cmaj, {G4,_,_,_, _,_,E4,_, B3,_,_,_, D4,_,_,_}},
    {Dmaj, {_,_,_,_, A3,_,_,_, D4,_,_,_, _,_,Fs4,_}},
    {Gmaj, {B4,_,_,A4, G4,_,_,_, D4,_,_,_, e(D4),_,_,_}},
    {Bm,   {_,_,Fs4,_, A4,_,_,_, _,_,B4,_, D5,_,_,_}},
    {Cmaj, {E5,_,_,_, _,_,e(E5),_, D5,_,_,_, B4,_,_,_}},
    {Gmaj, {A4,_,_,_, G4,_,_,_, _,_,_,_, _,_,D4,_}},
    {Am,   {C4,_,_,_, _,_,A3,_, E4,_,_,_, _,_,G4,_}},
    {Bm,   {Fs4,_,_,_, _,_,D4,_, B3,_,_,_, _,_,_,_}},
    {Cmaj, {_,_,E4,_, G4,_,A4,_, B4,_,_,_, _,_,D5,_}},
    {Bdom, {B4,_,_,_, e(B4),_,_,_, _,_,_,_, _,_,_,_}},
    {Em,   {E4,_,_,_, _,_,_,_, _,_,e(B4),_, _,_,_,_}},
    {Cmaj, {_,_,_,_, _,_,_,_, _,_,e(G4),_, _,_,_,_}},
    {Amaj, {Cs4,_,_,_, _,_,_,_, _,_,e(E4),_, _,_,_,_}},
    {Am,   {C4,_,_,_, _,_,_,_, _,_,e(G4),_, _,_,_,_}},
    {Em,   {B3,_,_,_, D4,_,_,_, E4,_,_,_, _,_,_,_}},
    {Fmaj, {C4,_,_,_, _,_,A3,_, _,_,C4,_, E4,_,_,_}},
    {Am,   {A4,_,_,_, e(A4),_,_,_, G4,_,_,_, E4,_,_,_}},
    {Bdom, {Eb4,_,_,_, _,_,Fs4,_, _,_,B3,_, _,_,_,_}}
};

/* Over the clouds. The whistle becomes a dancing fiddle. */
static const Bar free_ride[] = {
    {Gmaj, {B4,_,D5,_, G5,_,_,Fs5, D5,_,B4,_, A4,_,G4,_}},
    {Dmaj, {A4,_,_,_, D5,_,_,E5, Fs5,_,D5,_, _,_,A4,_}},
    {Em,   {B4,_,E5,_, G5,_,_,E5, D5,_,B4,_, G4,_,A4,_}},
    {Cmaj, {G4,_,_,_, e(G4),_,_,_, E4,_,G4,_, A4,_,B4,_}},
    {Gmaj, {D5,_,_,B4, G4,_,A4,_, B4,_,_,_, G4,_,D5,_}},
    {Amaj, {Cs5,_,_,_, E5,_,_,_, A5,_,_,_, e(E5),_,_,_}},
    {Am,   {C5,_,_,_, B4,_,A4,_, E4,_,_,A4, G4,_,E4,_}},
    {Dmaj, {Fs4,_,_,_, _,_,A4,_, D5,_,_,_, _,_,A4,_}}
};

/* Locking couplers. Bass and cross-beats move against slow melody. */
static const Bar hold[] = {
    {Em,   {E4,_,_,_, _,_,_,_, _,_,B4,_, e(B4),_,_,_}},
    {Em,   {_,_,_,_, _,_,_,_, _,_,D5,_, B4,_,_,_}},
    {Fmaj, {A4,_,_,_, _,_,_,_, _,_,C5,_, e(C5),_,_,_}},
    {Bdom, {B4,_,_,_, _,_,_,_, _,_,_,_, Fs4,_,_,_}},
    {Em,   {G4,_,_,_, _,_,e(G4),_, _,_,_,_, _,_,E4,_}},
    {Am,   {A4,_,_,_, _,_,e(A4),_, _,_,_,_, _,_,B4,_}},
    {Fmaj, {C5,_,_,_, _,_,_,_, _,_,A4,_, G4,_,_,_}},
    {Bdom, {Fs4,_,_,_, _,_,_,_, _,_,Eb4,_, _,_,_,_}}
};

/* Constellations. A music box in 6/8. */
static const Bar pick[] = {
    {Cmaj, {E5,_,_,_,e(E5),_, B4,_,_,G4,_,_}},
    {Bm,   {D5,_,_,_,e(D5),_, _,_,_,A4,_,_}},
    {Am,   {C5,_,_,B4,_,_, A4,_,_,_,_,G4}},
    {Em,   {B4,_,_,_,_,_, _,_,_,E4,_,_}},
    {Cmaj, {G4,_,_,_,_,_, E4,_,_,D4,_,_}},
    {Dsus, {A4,_,_,_,_,_, _,_,_,G4,_,_}},
    {Em,   {B4,_,_,_,_,_, D5,_,_,B4,_,_}},
    {Gmaj, {G4,_,_,_,_,_, _,_,_,_,_,_}}
};

/* Crown of sparks. A major-mode brass answer to the title. */
static const Bar jackpot[] = {
    {Emaj, {E4,_,_,B4, E5,_,_,B4, Ab5,_,_,_, E5,_,_,_}},
    {Amaj, {A5,_,_,_, _,_,E5,_, Cs5,_,_,_, B4,_,A4,_}},
    {Fsm,  {Fs4,_,A4,_, Cs5,_,_,_, E5,_,_,_, Fs5,_,_,_}},
    {Bdom, {Eb5,_,_,_, _,_,B4,_, Fs5,_,_,_, _,_,B4,_}},
    {Emaj, {E5,_,_,_, B4,_,_,_, Ab4,_,_,_, B4,_,_,_}},
    {Db,   {Cs5,_,_,_, _,_,E5,_, Ab5,_,_,_, e(E5),_,_,_}},
    {Amaj, {A5,_,_,_, E5,_,_,_, Cs5,_,_,_, A4,_,_,_}},
    {Bdom, {B4,_,_,_, _,_,_,_, B3,_,B4,_, _,_,_,_}}
};

/* Red wind. Gallop across the trestle. */
static const Bar quest[] = {
    {Em,   {E4,_,_,G4,_,_, B4,_,_,D5,_,B4}},
    {Dsus, {A4,_,_,_,_,_, _,_,_,G4,_,A4}},
    {Cmaj, {B4,_,_,_,D5,_, E5,_,_,B4,_,G4}},
    {Am,   {A4,_,_,_,_,_, _,_,_,E4,_,_}},
    {Em,   {G4,_,_,_,B4,_, D5,_,_,B4,_,_}},
    {Eb,   {Bb4,_,_,_,_,_, G4,_,_,D4,_,_}},
    {Am,   {E4,_,_,_,G4,_, A4,_,_,C5,_,_}},
    {Bdom, {B4,_,_,_,_,_, Fs4,_,_,Eb4,_,_}}
};

/* Bass, offbeat stabs and brushed wheels. Steps 1-3 on the last row
 * mark a hat, a brush and an axle thump respectively. */
static const Groove rhythm[SONG_COUNT] = {
    {{1,_,_,_, _,_,2,_, 3,_,_,_, 2,_,_,_},
     {_,_,4,_, 5,_,_,_, _,_,6,_, _,_,5,_},
     {3,_,_,_, _,_,1,_, 2,_,_,_, _,_,1,_}},
    {{1,_,_,_, _,_,2,_, _,_,3,_, _,_,2,_},
     {_,_,_,4, _,_,5,_, _,_,_,6, _,_,5,_},
     {3,_,_,1, 2,_,_,_, _,_,_,1, 2,_,_,_}},
    {{1,_,_,_, 2,_,3,_, 1,_,_,_, 2,_,3,_},
     {_,_,4,_, _,_,5,_, _,_,6,_, _,_,7,_},
     {3,_,1,_, 2,_,1,_, 3,_,1,_, 2,_,1,_}},
    {{1,_,_,2, _,_,1,_, _,_,3,_, 2,_,_,_},
     {_,_,_,_, 5,_,_,_, _,4,_,_, _,_,6,_},
     {3,_,_,1, _,_,1,_, 3,_,_,1, _,_,1,_}},
    {{1,_,_,_, _,_,2,_, _,_,_,_},
     {_,_,4,_, 5,_,_,_, 6,_,5,_},
     {_,_,_,_, _,_,_,_, _,_,_,_}},
    {{1,_,_,1, 3,_,_,2, 1,_,_,1, 3,_,_,2},
     {4,_,5,_, 6,_,7,_, 8,_,7,_, 6,_,5,_},
     {3,_,1,_, 2,_,_,1, 3,_,1,_, 2,_,1,1}},
    {{1,_,2,1, _,_,3,_, 2,1,_,_},
     {_,_,_,5, _,6,_,_, _,5,_,4},
     {3,_,1,_, _,1,2,_, 1,_,_,1}}
};
#define SCORE(data,steps,ticks,swing,duty,env) \
    {data, sizeof(data)/sizeof(Bar), steps, ticks, swing, duty, env}
static const Song scores[SONG_COUNT] = {
    SCORE(title,    16, 9,0,0x80,0x84),
    SCORE(game,     16, 9,2,0x40,0x63),
    SCORE(free_ride,16, 7,1,0x80,0x73),
    SCORE(hold,     16, 8,0,0x40,0x63),
    SCORE(pick,     12,11,0,0x00,0x64),
    SCORE(jackpot,  16, 6,0,0x80,0x93),
    SCORE(quest,    12, 8,0,0x80,0x73)
};

/* Effects temporarily own pulse 1 and the noise channel. All pitches
 * are written as notes so the coin and cascade tones can share a key. */
typedef struct {
    uint8_t length, note, volume, duty, grit, attack;
} Hit;
#define END {0,0,0,0,0,0}
static const Hit menu_fx[]   = {{4,B4,0x41,0x80,0,0},END};
static const Hit accept_fx[] = {{4,B4,0x61,0x40,0,0},{7,E5,0x52,0x40,0,0},END};
static const Hit back_fx[]   = {{3,G4,0x51,0x80,0,0},{6,E4,0x41,0x80,0,0},END};
static const Hit windup[]    = {
    {4,E3,0x81,0x80,0x43,0x72},{4,B3,0x51,0x40,0x61,0x31},
    {5,E4,0x41,0x40,0x54,0x32},{6,_,0,0,0x45,0x32},
    {5,_,0,0,0x44,0x32},{4,_,0,0,0x43,0x32},{4,_,0,0,0x42,0x32},END
};
static const Hit stop_fx[]  = {
    {2,E4,0x81,0x40,0x33,0x71},{6,E3,0x61,0x80,0x64,0x41},END
};
static const Hit wildfire[] = {
    {3,E4,0x71,0x80,0x64,0x63},{3,G4,0x71,0x80,0,0},
    {3,B4,0x71,0x40,0x44,0x43},{3,D5,0x71,0x40,0,0},
    {7,E5,0x82,0x40,0x31,0x33},{8,B4,0x42,0x40,0,0},END
};
static const Hit scatter[]  = {{4,B4,0x62,0x40,0x42,0x31},{12,E5,0x72,0x40,0,0},END};
static const Hit drop_fx[] = {
    {3,E4,0x51,0x80,0x44,0x41},{4,B3,0x51,0x80,0,0},
    {6,E3,0x61,0x80,0x63,0x41},END
};
static const Hit mult[]     = {{3,E4,0x71,0x40,0,0},{8,B4,0x72,0x40,0,0},END};
static const Hit whistle[]  = {
    {5,B4,0x82,0x80,0x54,0x54},{11,E5,0x83,0x80,0,0},
    {3,_,0,0,0x41,0x33},{5,D5,0x72,0x80,0,0},
    {16,B4,0x83,0x80,0x32,0x35},END
};
static const Hit lock_fx[]  = {
    {3,B3,0x81,0x80,0x43,0x61},{3,E3,0x71,0x80,0x64,0x51},
    {9,B4,0x52,0x40,0,0},END
};
static const Hit pick_fx[]  = {
    {4,B4,0x62,0x00,0x23,0x31},{5,D5,0x52,0x00,0,0},
    {7,E5,0x62,0x00,0,0},{10,B5,0x42,0x00,0,0},END
};
static const Hit coin[]    = {{4,E5,0x41,0x40,0x31,0x21},END};
static const Hit win_fx[]  = {
    {4,G4,0x61,0x40,0,0},{4,B4,0x61,0x40,0,0},
    {11,E5,0x72,0x40,0x33,0x21},END
};
static const Hit big[]     = {
    {4,E4,0x72,0x80,0x54,0x62},{4,B4,0x72,0x80,0,0},
    {7,D5,0x72,0x80,0,0},{4,B4,0x62,0x80,0x42,0x32},
    {4,G4,0x72,0x80,0,0},{5,B4,0x72,0x80,0,0},
    {14,E5,0x83,0x80,0x32,0x43},END
};
static const Hit comet[]   = {
    {4,E3,0x91,0x80,0x65,0x82},{4,B3,0x81,0x80,0x54,0x71},
    {4,E4,0x81,0x80,0x44,0x61},{4,Ab4,0x81,0x80,0x35,0x51},
    {4,B4,0x81,0x80,0x32,0x41},{4,E5,0x81,0x40,0x31,0x31},
    {8,Ab5,0x72,0x40,0,0},{4,Fs5,0x61,0x80,0,0},
    {16,E5,0x94,0x80,0x34,0x55},END
};
static const Hit dragon[]   = {
    {3,B3,0x71,0x40,0x74,0x62},{3,E4,0x71,0x40,0x65,0x42},
    {2,Fs4,0x71,0x40,0,0},{3,E4,0x71,0x40,0x56,0x42},
    {4,B3,0x71,0x80,0x65,0x42},{8,E3,0x72,0x80,0x74,0x42},END
};
static const Hit unlock[]   = {
    {4,E4,0x71,0x40,0x53,0x51},{4,A4,0x71,0x40,0,0},
    {4,B4,0x71,0x40,0,0},{8,E5,0x72,0x40,0x42,0x31},
    {12,A5,0x62,0x40,0,0},END
};
static const Hit *const effects[FX_COUNT_MAX] = {
    menu_fx, accept_fx, back_fx, windup, stop_fx, wildfire, scatter,
    drop_fx, mult, whistle, lock_fx, pick_fx, coin, win_fx, big,
    comet, dragon, unlock
};
static const uint8_t scale[8] = {0,3,5,7,10,12,15,17};
static const uint8_t wheel[] = {0x42,0x54,0x43,0x54};
#undef _

static const Hit *current;
static uint8_t music, sound, tune, bar, pos, ticks, gate, repeat;
static uint8_t buzz, vibrato, air, fx_wait, transpose, effect;
static uint16_t lead;

static void noise(uint8_t grit, uint8_t attack) {
    NR42_REG = attack;
    NR43_REG = grit;
    NR44_REG = 0x80;
}

static void strike(uint8_t note, uint8_t duty, uint8_t volume) {
    uint16_t period = pitch[note];
    NR11_REG = duty;
    NR12_REG = volume;
    NR13_REG = period;
    NR14_REG = 0x80 | (period >> 8);
}

static void quiet_keys(void) {
    NR12_REG = 0x08;
    NR14_REG = 0x80;
    NR42_REG = 0x08;
    NR44_REG = 0x80;
}

static void quiet_lead(void) {
    NR22_REG = 0x08;
    NR24_REG = 0x80;
    NR32_REG = 0;
    gate = vibrato = 0;
}

void audio_init(void) BANKED {
    uint8_t i;
    NR52_REG = 0;
    NR52_REG = 0x80;
    NR10_REG = 0;
    NR30_REG = 0;
    for(i = 0; i < 16; ++i) AUD3WAVE[i] = bass_wave[i];
    NR30_REG = 0x80;
    quiet_keys();
    quiet_lead();
    NR50_REG = 0x77;
    NR51_REG = 0xff;
    tune = SONG_COUNT;
    music = sound = 1;
    current = 0;
    air = fx_wait = 0;
}

void audio_mix(uint8_t music_on, uint8_t sfx_on) BANKED {
    if(sound && !sfx_on && (current || air)) {
        current = 0;
        air = fx_wait = 0;
        quiet_keys();
    }
    if(music && !music_on) {
        quiet_lead();
        if(!current && !air) quiet_keys();
    }
    music = music_on;
    sound = sfx_on;
}

void audio_music(uint8_t song) BANKED {
    if(song == tune || song >= SONG_COUNT) return;
    if(tune < SONG_COUNT) {
        quiet_lead();
        if(!current && !air) quiet_keys();
    }
    tune = song;
    ticks = bar = pos = repeat = 0;
}

void audio_fx(uint8_t event, uint8_t step) BANKED {
    if(!sound || event >= FX_COUNT_MAX) return;
    /* Do not let a counting tick clip a reveal or fanfare. */
    if(event == FX_COUNT && current && effect != FX_COUNT) return;
    air = event == FX_SPIN ? 114 : 0;
    switch(event) {
    case FX_STOP:
    case FX_SCATTER:
    case FX_LOCK:
        transpose = scale[step > 4 ? 4 : step];
        break;
    case FX_DROP:
    case FX_MULT:
        transpose = scale[step > 7 ? 7 : step];
        break;
    case FX_COUNT:
        transpose = scale[step & 7u];
        break;
    default:
        transpose = 0;
    }
    effect = event;
    current = effects[event];
    fx_wait = 0;
}

static void play_fx(void) {
    if(air) --air;
    if(fx_wait && --fx_wait) return;
    if(current) {
        fx_wait = current->length;
        if(fx_wait) {
            if(current->note) strike(current->note+transpose, current->duty, current->volume);
            if(current->attack) noise(current->grit,current->attack);
            ++current;
            return;
        }
        current = 0;
    }
    if(air) {
        noise(wheel[buzz++ & 3u],0x22);
        fx_wait = 4;
    }
}

static void play_step(void) {
    const Song *s = &scores[tune];
    const Groove *g = &rhythm[tune];
    const Bar *b = &s->bars[bar];
    const uint8_t *h = chord[b->harmony];
    uint8_t note;
    uint16_t period;
    ticks = s->duration;
    if(pos & 1u) ticks -= s->swing;
    else ticks += s->swing;
    note = b->melody[pos];
    if(note) {
        lead = pitch[note & 127u];
        NR21_REG = s->duty;
        NR22_REG = (note & 128u) ? 0x32 : s->envelope;
        NR23_REG = lead;
        NR24_REG = 0x80 | (lead >> 8);
        vibrato = 25;
    }
    note = g->bass[pos];
    if(note) {
        period = pitch[h[note]];
        NR32_REG = 0x40;
        NR33_REG = period;
        NR34_REG = 0x80 | (period >> 8);
        gate = s->duration + 4;
    }
    if(!current && !air) {
        note = g->keys[pos];
        if(note) {
            if(repeat && note < 8) ++note;
            strike(h[note],0x40, (pos & 1u) ? 0x31 : 0x42);
        }
        switch(g->drums[pos]) {
        case 1: noise(0x31,0x21); break;
        case 2: noise(0x44,0x32); break;
        case 3: noise(0x65,0x41); break;
        }
    }
    if(++pos == s->steps) {
        pos = 0;
        if(++bar == s->length) {
            bar = 0;
            repeat ^= 1u;
        }
    }
}

void audio_tick(void) BANKED {
    uint16_t period;
    if(current || air) play_fx();
    if(!music || tune >= SONG_COUNT) return;
    if(gate) {
        --gate;
        if(gate == 5) NR32_REG = 0x60;
        if(!gate) NR32_REG = 0;
    }
    if(!ticks || !--ticks) play_step();
    else if(vibrato && --vibrato < 16) {
        period = lead;
        if((vibrato & 7u) == 2) ++period;
        if((vibrato & 7u) == 6) --period;
        NR23_REG = period;
        NR24_REG = period >> 8;
    }
}
