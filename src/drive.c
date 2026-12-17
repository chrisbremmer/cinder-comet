#ifdef __SDCC
#pragma bank 13
#endif
#include "drive.h"

/* Drive has a separate six-symbol strip. The only Dragon on a fresh board
 * arrives at the center of the walking column. No tickets or retriggers. */
static uint8_t next_symbol(Engine *e) {
    uint32_t x = e->rng;
    uint8_t n;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    e->rng = x;
    n = (uint8_t)((uint8_t)(x >> 24) + (uint8_t)(x >> 16));
    if (n < 54) return 0;
    if (n < 106) return 1;
    if (n < 152) return 2;
    if (n < 194) return 3;
    if (n < 229) return 4;
    return 5;
}

static const uint8_t paths[5][5] = {
    {0,3,6,9,12}, {1,4,7,10,13}, {2,5,8,11,14},
    {0,4,8,10,12}, {2,4,6,10,14}
};

static void evaluate(Engine *e, Drive *d) {
    uint8_t i, j, id, pos, cell, sum = 0;
    uint8_t price[18];
    uint16_t mask;
    engine_table(price);
    e->marks = 0;
    for (i = 0; i < 5; ++i) {
        mask = 0;
        id = ENG_WILD;
        for (j = 0; j < 5; ++j) {
            pos = paths[i][j];
            cell = e->board[pos];
            if (cell == ENG_TICKET) break;
            if (id == ENG_WILD) id = cell;
            if (cell != ENG_WILD && cell != id) break;
            mask |= (uint16_t)(1u << pos);
        }
        if (j >= 3) {
            if (id == ENG_WILD) id = 5;
            sum += price[id * 3 + j - 3];
            e->marks |= mask;
        }
    }
    e->pay = (uint16_t)sum * e->mult * d->stake;
    e->win += e->pay;
}

static void landing(Engine *e) {
    uint8_t i;
    ++e->used;
    --e->left;
    e->phase = ENG_ROLL;
    e->fall = 0;
    e->marks = 0;
    e->dragon = e->left + 1;
    for (i = 0; i < 15; ++i) e->board[i] = next_symbol(e);
    e->board[3*e->left + 1] = ENG_WILD;
}

static void ignite(Engine *e, Drive *d) {
    /* Each overflow scale belongs to the triggering stake. Retain its
     * full weight for the next threshold. */
    uint16_t fuel = d->charge;
    d->scales -= DRIVE_LIMIT;
    d->charge = (uint16_t)d->scales * e->stake;
    d->stake = (uint8_t)((fuel - d->charge) / DRIVE_LIMIT);
    d->active = 1;
    e->bonus = ENG_DRIVE;
    e->mult = 1;
    e->tickets = 0;
    e->count = 0;
    e->left = DRIVE_SPINS;
    e->used = 0;
    landing(e);
}

static void tumble(Engine *e, Drive *d) {
    uint8_t start, src, dst;
    for (start = 0; start < 15; start += 3) {
        dst = start + 3;
        src = dst;
        while (src > start) {
            --src;
            if (!(e->marks & (1u << src))) {
                --dst;
                e->board[dst] = e->board[src];
            }
        }
        while (dst > start) e->board[--dst] = next_symbol(e);
    }
    ++d->falls;
    if (e->mult < DRIVE_CAP) ++e->mult;
    ++e->fall;
    e->dragon = 0;
    e->phase = ENG_FALL;
    evaluate(e, d);
}

void drive_spin(Engine *e, Drive *d, uint8_t stake) ENG_BANK {
    uint8_t i;
    if ((e->phase != ENG_DONE && e->phase != ENG_IDLE) || !stake || stake > 10) return;
    engine_spin(e, stake, 0);
    d->earned = d->falls = d->active = d->jackpot = d->stake = 0;
    if (e->count >= 3) return;
    for (i = 0; i < 15; ++i) if (e->board[i] == ENG_WILD) ++d->earned;
    d->scales += d->earned;
    d->charge += (uint16_t)stake * d->earned;
}

void drive_next(Engine *e, Drive *d, uint8_t choice) ENG_BANK {
    if (e->phase == ENG_IDLE || e->phase >= ENG_DONE) return;
    if (!d->active) {
        engine_next(e, choice);
        if (e->phase == ENG_DONE && d->scales >= DRIVE_LIMIT) ignite(e, d);
        return;
    }
    e->pay = 0;
    if (e->phase == ENG_ROLL) {
        uint8_t i = e->left * 3;
        e->board[i] = e->board[i+1] = e->board[i+2] = ENG_WILD;
        e->phase = ENG_EXPAND;
        evaluate(e, d);
    } else if (e->marks && e->fall < 3) {
        tumble(e, d);
    } else if (e->left) {
        landing(e);
    } else {
        d->active = 0;
        e->phase = ENG_DONE;
        e->marks = 0;
        if (d->falls >= DRIVE_GOAL) {
            d->jackpot = 1;
            e->prize = DRIVE_POT * d->stake;
            e->pay = e->prize;
            e->win += e->pay;
        }
    }
}
