#ifndef ENGINE_H
#define ENGINE_H
#include <stdint.h>
#ifdef __SDCC
#include <gb/gb.h>
#define ENG_BANK BANKED
#else
#define ENG_BANK
#endif

#define ENG_WILD 6u
#define ENG_TICKET 7u
#define ENG_FREE 1u
#define ENG_FREIGHT 2u

enum {
    ENG_IDLE,   /* Ready for a paid spin. */
    ENG_ROLL,   /* New board. Animate reels, then marks and pay. */
    ENG_FALL,   /* New board. Animate gravity, then marks and pay. */
    ENG_EXPAND, /* Dragon replaced a full column. Animate, then marks and pay. */
    ENG_CHOICE, /* Choose free spins (0) or freight (1). */
    ENG_HOLD,   /* Cargo values in stake units. marks = newly locked positions. */
    ENG_PICK,   /* Choose a sealed crate (0,1,2). */
    ENG_DONE    /* Credit win exactly once, in the same save as the credit change. */
};

typedef struct Engine {
    uint32_t rng;
    uint32_t win;       /* Total paid cycle gross credits, including this step. */
    uint16_t jp[4];     /* Progressive meters, stake multiples, indices 0..3. */
    uint16_t pay;       /* Credits added on this step only. */
    uint16_t marks;     /* Bit i = winning cell (or new lock) at board[i]. */
    uint16_t tickets;   /* Original roll's ticket mask. */
    uint8_t board[15];  /* Reel-major, top first. IDs 0..5, wild 6, ticket 7. */
    uint8_t cargo[15];  /* Zero means empty. Otherwise face value in stake units. */
    uint8_t crates[3];  /* Sealed until picked. Stake multiples. */
    uint8_t phase;      /* ENG_IDLE .. ENG_DONE */
    uint8_t stake;      /* 1..10 */
    uint8_t mod;        /* 0 classic, 1 extra free, 2 extra try, 3 hotter falls */
    uint8_t bonus;      /* 0 base, ENG_FREE, ENG_FREIGHT */
    uint8_t fall;       /* 0 on a fresh roll. */
    uint8_t mult;       /* Current line multiplier. */
    uint8_t dragon;     /* 1..5 on a pending or expanded column, else 0. */
    uint8_t count;      /* Ticket count from original roll before expansion. */
    uint8_t left;       /* Free spins remaining after this board. */
    uint8_t used;       /* Free spins already rolled. */
    uint8_t tries;      /* Remaining hold attempts. */
    uint8_t locked;     /* Total locked cells. */
    uint8_t tier;       /* 0 none, 1 MINI ... 4 GRAND on ENG_DONE. */
    uint8_t pick;       /* Chosen crate index on ENG_DONE. */
    uint16_t prize;     /* Jackpot only, in credits, on ENG_DONE. */
    uint8_t clock;      /* Progressive tick counter. */
} Engine;

void engine_init(Engine *g, uint32_t seed) ENG_BANK;
void engine_spin(Engine *g, uint8_t stake, uint8_t mod) ENG_BANK;
void engine_next(Engine *g, uint8_t choice) ENG_BANK;
/* 18 bytes. For symbol i, positions i*3..i*3+2 pay for 3,4,5 in stake units. */
void engine_table(uint8_t *dest) ENG_BANK;
#endif
