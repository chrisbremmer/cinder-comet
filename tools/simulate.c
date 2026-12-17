/* Host-only. Link the same src/engine.c that is banked into the cartridge. */
#include "engine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BOOT 0x1a24d3b5u
#define TRIALS 5000000u
typedef unsigned long long Count;

static const char *const phase[] = {
    "idle", "roll", "fall", "expand", "choice", "hold", "pick", "done"
};

static void trace(uint32_t seed, unsigned route, unsigned pick, unsigned mod) {
    Engine g;
    engine_init(&g, seed);
    engine_spin(&g, 1, mod);
    for (;;) {
        printf("%-6s rng=%08x mode=%d board=", phase[g.phase], (unsigned)g.rng, g.bonus);
        for (unsigned i = 0; i < 15; ++i) printf("%d", g.board[i]);
        printf(" marks=%04x fall=%d x%d dragon=%d t=%d left=%d held=%d tries=%d",
               g.marks, g.fall, g.mult, g.dragon, g.count, g.left, g.locked, g.tries);
        if (g.bonus == ENG_FREIGHT) {
            printf(" cargo=");
            for (unsigned i = 0; i < 15; ++i) printf("%d", g.cargo[i]);
            printf(" crates=%d%d%d", g.crates[0], g.crates[1], g.crates[2]);
        }
        printf(" paid=%d gross=%u tier=%d\n", g.pay, (unsigned)g.win, g.tier);
        if (g.phase == ENG_DONE) return;
        engine_next(&g, g.phase == ENG_PICK ? pick : route);
    }
}

static int seeds(void) {
    static const char *const events[] = {
        "miss", "tie", "profit", "second fall", "tickets", "free dragon",
        "retrigger", "freight no JP", "mini", "minor", "major", "grand"
    };
    unsigned seen = 0;
    for (uint32_t n = 0; n < 1000000; ++n) {
        uint32_t seed = BOOT + n * 0x9e3779b9u;
        for (unsigned route = 0; route < 2; ++route) {
            Engine g;
            engine_init(&g, seed);
            engine_spin(&g, 1, 0);
            unsigned flags = 0;
            for (;;) {
                if (!g.bonus && g.phase == ENG_EXPAND) flags |= 1u << 3;
                if (g.phase == ENG_CHOICE) flags |= 1u << 4;
                if (g.bonus == ENG_FREE) {
                    if (g.phase == ENG_EXPAND && !g.fall) flags |= 1u << 5;
                    if (g.left + g.used > 5) flags |= 1u << 6;
                }
                if (g.phase == ENG_DONE) break;
                engine_next(&g, g.phase == ENG_PICK ? 0 : route);
            }
            if (!g.bonus) flags |= 1u << (g.win > 1 ? 2 : g.win);
            if (g.bonus == ENG_FREIGHT) flags |= 1u << (7 + g.tier);
            for (unsigned i = 0; i < 12; ++i) {
                if ((flags & ~seen) & (1u << i)) {
                    printf("%-14s --trace 0x%08x %d 0 0  gross %u\n",
                           events[i], (unsigned)seed, route, (unsigned)g.win);
                }
            }
            seen |= flags;
            if (seen == 4095) return 0;
        }
    }
    return 1;
}

typedef struct {
    Count gross[2][4], wins[2][4], rolls[2], expands[2], retriggers;
    Count triggers, tiers[5], hold_turns, locks, prizes, freight;
    Count hist[8], total, sumsq, depleted[2];
    unsigned max, longest;
} Stats;

static void simulate(unsigned n, unsigned seed, unsigned mod, unsigned route) {
    Engine g;
    Stats s = {0};
    int bankroll[2] = {0,0};
    engine_init(&g, seed);
    for (unsigned i = 0; i < n; ++i) {
        if (i % 1000 == 0) {
            bankroll[0] = 100;
            bankroll[1] = 1000;
        }
        engine_spin(&g, 1, mod);
        unsigned steps = 0, held = 0;
        for (;;) {
            ++steps;
            assert(steps <= 80);
            if (g.phase == ENG_DONE) break;
            if (g.phase == ENG_CHOICE) ++s.triggers;
            else if (g.phase == ENG_HOLD) ++held;
            else if (g.phase != ENG_PICK) {
                unsigned b = g.bonus == ENG_FREE;
                if (g.phase == ENG_ROLL) {
                    ++s.rolls[b];
                    if (b && g.count >= 3) ++s.retriggers;
                }
                if (g.phase == ENG_EXPAND && !g.fall) ++s.expands[b];
                s.gross[b][g.fall] += g.pay;
                if (g.pay) ++s.wins[b][g.fall];
            }
            /* Independent of crate contents. Always choose the left crate. */
            engine_next(&g, g.phase == ENG_PICK ? 0 : route);
        }
        if (g.bonus == ENG_FREIGHT) {
            s.hold_turns += held - 1;
            s.locks += g.locked;
            s.prizes += g.prize;
            s.freight += g.pay;
            ++s.tiers[g.tier];
        }
        unsigned w = g.win;
        if (w > s.max) s.max = w;
        if (steps > s.longest) s.longest = steps;
        ++s.hist[w < 2 ? w : w < 5 ? 2 : w < 10 ? 3 : w < 25 ? 4 :
                 w < 50 ? 5 : w < 100 ? 6 : 7];
        s.total += w;
        s.sumsq += (Count)w * w;
        for (unsigned b = 0; b < 2; ++b) {
            if (bankroll[b] > 0) bankroll[b] += (int)w - 1;
            if (i % 1000 == 999 && bankroll[b] == 0) ++s.depleted[b];
        }
    }
    double k = (double)n;
    double trig = s.triggers ? (double)s.triggers : 1.0;
    double ev = s.total / k;
    double sd = sqrt(s.sumsq / k - ev * ev);
    printf("\nmod=%u  choice=%s  starts=%u  seed=0x%08x\n",
           mod, route ? "freight" : "free", n, seed);
    printf("return %.7f  SD %.4f  hit %.7f  net-positive %.7f  max %u  longest %u steps\n",
           ev, sd, 1 - s.hist[0] / k, 1 - (s.hist[0] + s.hist[1]) / k, s.max, s.longest);
    printf("gross 0 / 1 / 2-4 / 5-9 / 10-24 / 25-49 / 50-99 / 100+   ");
    for (unsigned i = 0; i < 8; ++i) printf("%llu ", s.hist[i]);
    printf("\ntrigger %llu (%.7f)", s.triggers, s.triggers / k);
    Count accounted = s.freight;
    for (unsigned b = 0; b < 2; ++b) {
        if (!s.rolls[b]) continue;
        double r = (double)s.rolls[b];
        Count amount = 0;
        printf("\n%s rolls %llu, gross per roll by fall", b ? "free" : "base", s.rolls[b]);
        for (unsigned i = 0; i < 4; ++i) {
            printf(" %.7f", s.gross[b][i] / r);
            amount += s.gross[b][i];
        }
        printf(" = %.7f, hit by fall", amount / r);
        for (unsigned i = 0; i < 4; ++i) printf(" %.7f", s.wins[b][i] / r);
        printf("\n");
        accounted += amount;
        if (b) printf("initial expansion %.7f, retrigger symbols %llu, mean rolls %.6f, free EV %.6f\n",
                      s.expands[b] / r, s.retriggers, r / trig, amount / trig);
    }
    assert(accounted == s.total);
    if (route) {
        printf("mean respins %.5f, locks %.5f, jackpot EV %.6f, freight EV %.6f\n",
               s.hold_turns / trig, s.locks / trig, s.prizes / trig, s.freight / trig);
        printf("none / MINI / MINOR / MAJOR / GRAND  ");
        for (unsigned i = 0; i < 5; ++i) printf("%llu ", s.tiers[i]);
        printf("\n");
    }
    printf("1000-start blocks depleted at 100 / 1000 units  %llu / %llu of %u\n",
           s.depleted[0], s.depleted[1], n / 1000);
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--seeds")) return seeds();
    if (argc == 6 && !strcmp(argv[1], "--trace")) {
        unsigned route = strtoul(argv[3], NULL, 0);
        unsigned pick = strtoul(argv[4], NULL, 0);
        unsigned mod = strtoul(argv[5], NULL, 0);
        if (route > 1 || pick > 2 || mod > 3) return 2;
        trace((uint32_t)strtoul(argv[2], NULL, 0), route, pick, mod);
        return 0;
    }
    unsigned all = argc > 1 && !strcmp(argv[1], "--all");
    unsigned n = argc > 1 + (int)all ? strtoul(argv[1 + all], NULL, 0) : TRIALS;
    unsigned seed = argc > 2 + (int)all ? strtoul(argv[2 + all], NULL, 0) : BOOT;
    if (!n || n > 100000000 || argc > 3 + (int)all) {
        fprintf(stderr, "Usage: simulate [--all] [starts [seed]] | --seeds | --trace seed route crate mod\n");
        return 2;
    }
    for (unsigned m = 0; m <= (all ? 3u : 0u); ++m) {
        simulate(n, seed, m, 0);
        simulate(n, seed, m, 1);
    }
    return 0;
}
