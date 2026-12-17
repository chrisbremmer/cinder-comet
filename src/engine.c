#ifdef __SDCC
#pragma bank 2
#endif
#include "engine.h"
#include <string.h>

/* All arrays and private calls stay with the evaluator in the same ROM bank. */
static const uint8_t prices[18] = {
    1,2,4,  1,2,5,  1,3,6,  2,4,8,  2,5,10,  3,7,15
};
static const uint8_t lines[5][5] = {
    {0,3,6,9,12}, {1,4,7,10,13}, {2,5,8,11,14},
    {0,4,8,10,12}, {2,4,6,10,14}
};
static const uint16_t bits[15] = {
    1,2,4,8,16,32,64,128,256,512,1024,2048,4096,8192,16384
};
static const uint8_t floors[4] = {5,12,25,80};
static const uint8_t ceilings[4] = {12,25,60,200};
static const uint8_t intervals[4] = {31,63,127,255};

static uint8_t draw(Engine *g) {
    uint32_t x = g->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->rng = x;
    return (uint8_t)((uint8_t)(x >> 24) + (uint8_t)(x >> 16));
}

static uint8_t symbol(Engine *g) {
    uint8_t u = draw(g);
    if (u < 50) return 0;
    if (u < 98) return 1;
    if (u < 140) return 2;
    if (u < 178) return 3;
    if (u < 210) return 4;
    if (u < 236) return 5;
    if (u < 245) return ENG_WILD;
    return ENG_TICKET;
}

/* A path is scored once. Wild-only prefixes followed by a regular symbol
 * use that symbol. A path containing exclusively wilds pays as the top ID. */
static void score(Engine *g) {
    uint8_t i, j, k, s, id;
    uint16_t mask;
    uint8_t amount = 0;
    for (i = 0; i < 5; ++i) {
        mask = 0;
        id = ENG_WILD;
        for (j = 0; j < 5; ++j) {
            k = lines[i][j];
            s = g->board[k];
            if (s == ENG_TICKET) break;
            if (id == ENG_WILD) id = s;
            if (s != ENG_WILD && s != id) break;
            mask |= bits[k];
        }
        if (j >= 3) {
            if (id == ENG_WILD) id = 5;
            g->marks |= mask;
            amount += prices[id * 3 + j - 3];
        }
    }
    g->pay = (uint16_t)amount * g->mult * g->stake;
    g->win += g->pay;
}

static void roll(Engine *g) {
    uint8_t i, s;
    g->phase = ENG_ROLL;
    g->fall = 0;
    g->mult = 1;
    g->dragon = 0;
    g->count = 0;
    g->tickets = 0;
    if (g->bonus == ENG_FREE) {
        --g->left;
        ++g->used;
        g->mult = 2;
    }
    for (i = 0; i < 15; ++i) {
        s = symbol(g);
        g->board[i] = s;
        if (s == ENG_TICKET) {
            g->tickets |= bits[i];
            ++g->count;
        } else if (s == ENG_WILD && g->bonus == ENG_FREE && !g->dragon) {
            g->dragon = (uint8_t)(1 + i / 3);
        }
    }
    if (g->bonus == ENG_FREE && g->count >= 3) {
        g->left += 2;
        if (g->left + g->used > 10) g->left = 10 - g->used;
    }
    if (!g->dragon) score(g);
}

static void drop(Engine *g) {
    uint8_t start, src, dst;
    for (start = 0; start < 15; start += 3) {
        dst = start + 3;
        src = dst;
        while (src > start) {
            --src;
            if (!(g->marks & bits[src])) {
                --dst;
                g->board[dst] = g->board[src];
            }
        }
        while (dst > start) g->board[--dst] = symbol(g);
    }
    g->marks = 0;
    g->phase = ENG_FALL;
    ++g->fall;
    ++g->mult;
    if (g->mod == 3 && g->fall == 1) ++g->mult;
    g->dragon = (g->fall == 2) ? 3 : 0;
    if (!g->dragon) score(g);
}

static uint8_t value(Engine *g) {
    uint8_t u = draw(g);
    if (u < 200) return 1;
    if (u < 236) return 2;
    if (u < 248) return 3;
    if (u < 254) return 5;
    return 8;
}

static void freight(Engine *g) {
    uint8_t i;
    g->phase = ENG_HOLD;
    g->bonus = ENG_FREIGHT;
    g->locked = g->count;
    g->marks = g->tickets;
    g->tries = (g->mod == 2) ? 4 : 3;
    g->mult = 1;
    g->dragon = 0;
    for (i = 0; i < 15; ++i) {
        if (g->marks & bits[i]) g->cargo[i] = 1;
    }
}

static void respin(Engine *g) {
    uint8_t i;
    g->marks = 0;
    if (!g->tries || g->locked == 15) {
        uint8_t u;
        /* Six equally likely arrangements, committed before user input. */
        do { u = draw(g); } while (u >= 252);
        g->crates[0] = 1 + (u % 3);
        g->crates[1] = 1 + ((u + 1 + (u & 1)) % 3);
        g->crates[2] = 6 - g->crates[0] - g->crates[1];
        g->phase = ENG_PICK;
        return;
    }
    --g->tries;
    for (i = 0; i < 15; ++i) {
        if (!g->cargo[i] && draw(g) < 16) {
            g->cargo[i] = value(g);
            ++g->locked;
            g->marks |= bits[i];
        }
    }
    if (g->marks) g->tries = (g->mod == 2) ? 4 : 3;
}

static void award(Engine *g, uint8_t choice) {
    uint8_t i, units;
    g->tier = 0;
    if (g->locked == 15) g->tier = 4;
    else if (g->locked == 14) g->tier = 3;
    else if (g->locked == 13) g->tier = 2;
    else if (g->locked >= 11) g->tier = 1;
    if (g->tier) {
        i = g->tier - 1;
        g->prize = g->jp[i] * g->stake;
        g->jp[i] = floors[i];
    }
    g->pick = choice;
    units = g->crates[choice];
    for (i = 0; i < 15; ++i) units += g->cargo[i];
    g->pay = g->prize + (uint16_t)units * g->stake;
    g->win += g->pay;
    g->phase = ENG_DONE;
}

void engine_table(uint8_t *dest) ENG_BANK {
    memcpy(dest, prices, sizeof prices);
}

void engine_init(Engine *g, uint32_t seed) ENG_BANK {
    uint8_t i;
    memset(g, 0, sizeof *g);
    g->rng = seed ? seed : 0x961ab35dUL;
    g->stake = 1;
    g->mult = 1;
    for (i = 0; i < 4; ++i) g->jp[i] = floors[i];
}

void engine_spin(Engine *g, uint8_t stake, uint8_t mod) ENG_BANK {
    uint8_t i;
    if ((g->phase != ENG_IDLE && g->phase != ENG_DONE) ||
        !stake || stake > 10 || mod > 3) return;
    ++g->clock;
    for (i = 0; i < 4; ++i) {
        if (!(g->clock & intervals[i]) && g->jp[i] < ceilings[i]) ++g->jp[i];
    }
    g->stake = stake;
    g->mod = mod;
    g->win = 0;
    g->marks = g->pay = g->prize = 0;
    g->bonus = g->left = g->used = 0;
    g->tries = g->locked = g->tier = g->pick = 0;
    memset(g->cargo, 0, sizeof g->cargo);
    memset(g->crates, 0, sizeof g->crates);
    roll(g);
}

void engine_next(Engine *g, uint8_t choice) ENG_BANK {
    if (g->phase == ENG_IDLE || g->phase >= ENG_DONE) return;
    if ((g->phase == ENG_CHOICE && choice > 1) ||
        (g->phase == ENG_PICK && choice > 2)) return;
    g->pay = 0;
    if (g->phase == ENG_HOLD) {
        respin(g);
    } else if (g->phase == ENG_PICK) {
        award(g, choice);
    } else if (g->phase == ENG_CHOICE) {
        if (choice) freight(g);
        else {
            g->bonus = ENG_FREE;
            g->left = (g->mod == 1) ? 7 : 5;
            roll(g);
        }
    } else if (g->dragon && g->phase != ENG_EXPAND) {
        uint8_t i = (g->dragon - 1) * 3;
        g->board[i] = g->board[i + 1] = g->board[i + 2] = ENG_WILD;
        g->phase = ENG_EXPAND;
        score(g);
    } else if (g->marks && g->fall < 3) {
        drop(g);
    } else {
        g->marks = 0;
        if (!g->bonus && g->count >= 3) g->phase = ENG_CHOICE;
        else if (g->left) roll(g);
        else g->phase = ENG_DONE;
    }
}
