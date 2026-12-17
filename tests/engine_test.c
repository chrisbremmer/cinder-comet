/* White-box host suite. No test hooks are compiled into the release ROM. */
#include "engine.c"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static unsigned pop(unsigned mask) {
    unsigned n = 0;
    while (mask) { mask &= mask - 1; ++n; }
    return n;
}

static void test_pay(void) {
    static const char paths[5][6] = { "00000", "11111", "22222", "01210", "21012" };
    static const uint8_t table[18] = {
        1,2,4, 1,2,5, 1,3,6, 2,4,8, 2,5,10, 3,7,15
    };
    uint8_t copy[18];
    engine_table(copy);
    assert(!memcmp(table, copy, sizeof table));
    Engine e;
    engine_init(&e, 1);
    /* Independent prefix checker. For each regular ID count how many
       consecutive matches including wilds. Highest length, then best price. */
    for (unsigned path = 0; path < 5; ++path) {
        for (unsigned r = 0; r < 32768; ++r) {
            unsigned cells[5];
            memset(e.board, 7, sizeof e.board);
            for (unsigned col = 0; col < 5; ++col) {
                cells[col] = col*3 + (paths[path][col] - '0');
                e.board[cells[col]] = (r >> (3*col)) & 7;
            }
            unsigned best = 0, matched = 0;
            for (unsigned id = 0; id < 6; ++id) {
                unsigned n = 0;
                while (n < 5 && (e.board[cells[n]] == id || e.board[cells[n]] == 6)) ++n;
                if (n >= 3 && n >= matched) {
                    unsigned v = table[3*id+n-3];
                    if (n > matched || v > best) { matched = n; best = v; }
                }
            }
            unsigned expected = 0;
            for (unsigned j = 0; j < matched; ++j) expected |= 1u << cells[j];
            e.marks = 0;
            e.win = 0;
            score(&e);
            assert(e.win == best && e.pay == best && e.marks == expected);
        }
    }
    puts("PASS 163840 paytable and prefix tests");
}

static void test_drop(void) {
    Engine e;
    engine_init(&e, 44);
    for (unsigned mask = 1; mask < 32768; ++mask) {
        e.marks = mask;
        e.fall = 1;
        e.mult = 2;
        for (unsigned i = 0; i < 15; ++i) e.board[i] = i & 7;
        drop(&e);
        assert(e.phase == ENG_FALL && e.fall == 2 && e.mult == 3 && e.dragon == 3);
        for (unsigned c = 0; c < 15; c += 3) {
            unsigned dest = c + pop((mask >> c) & 7);
            for (unsigned i = c; i < c+3; ++i) {
                if (!(mask & (1u << i))) assert(e.board[dest++] == (i & 7));
            }
            assert(dest == c+3);
        }
        engine_next(&e, 0);
        assert(e.phase == ENG_EXPAND && e.board[6] == 6 && e.board[7] == 6 && e.board[8] == 6);
    }
    puts("PASS all 32767 nonempty clear masks, gravity and expansion");
}

static void test_rng(void) {
    Engine e;
    engine_init(&e, 0);
    assert(e.rng != 0);
    unsigned bins[256] = {0}, pairs[256] = {0}, last = 0;
    const unsigned n = 1u << 21;
    for (unsigned i = 0; i < n; ++i) {
        unsigned v = draw(&e);
        assert(e.rng);
        ++bins[v];
        ++pairs[(last << 4) | (v >> 4)];
        last = v >> 4;
    }
    double chi = 0, serial = 0, expected = (double)n / 256;
    for (unsigned i = 0; i < 256; ++i) {
        chi += (bins[i]-expected)*(bins[i]-expected)/expected;
        serial += (pairs[i]-expected)*(pairs[i]-expected)/expected;
    }
    assert(chi < 390 && serial < 390);
    printf("PASS RNG smoke tests, 255 df. Byte chi-square %.2f, nibble pairs %.2f\n", chi, serial);
}

static void test_progressives(void) {
    static const uint8_t need[4] = {11,13,14,15};
    Engine e;
    engine_init(&e, 7);
    for (unsigned n = 1; n <= 32000; ++n) {
        e.phase = ENG_DONE;
        engine_spin(&e, 10, 0);
        for (unsigned i = 0; i < 4; ++i) {
            unsigned v = floors[i] + (n >> (5+i));
            assert(e.jp[i] == (v > ceilings[i] ? ceilings[i] : v));
        }
    }
    for (unsigned locks = 3; locks <= 15; ++locks) {
        Engine x = e;
        x.phase = ENG_PICK;
        x.locked = locks;
        x.bonus = ENG_FREIGHT;
        x.win = 7200;
        x.crates[2] = 3;
        unsigned tier = 0;
        for (unsigned i = 0; i < 4; ++i) if (locks >= need[i]) tier = i+1;
        for (unsigned i = 0; i < locks; ++i) x.cargo[i] = i < 3 ? 1 : 8;
        uint32_t before = x.rng;
        engine_next(&x, 2);
        assert(x.phase == ENG_DONE && x.tier == tier && x.rng == before);
        assert(x.prize == (tier ? ceilings[tier-1]*10 : 0));
        assert(x.win == 7200u + (6+(locks-3)*8)*10 + x.prize);
        for (unsigned i = 0; i < 4; ++i) {
            assert(x.jp[i] == (tier == i+1 ? floors[i] : ceilings[i]));
        }
        if (locks == 15) assert(x.win == 10220);
        Engine done = x;
        engine_next(&x, 1);
        assert(!memcmp(&done, &x, sizeof x));
    }
    puts("PASS capped progression, clock rollover, tier boundaries and isolated resets");
}

/* Saturate every scoring step. The independent upper-bound proof is in
   tests/theory.py. Raw retriggers start with wild-ticket-ticket on reel 1
   and a ticket in the middle cell of reel 3. */
static void witness(Engine *e, unsigned tickets) {
    e->mult = e->bonus ? 2 : 1;
    e->fall = e->dragon = e->marks = 0;
    memset(e->board, 5, sizeof e->board);
    if (tickets) {
        if (e->bonus) {
            e->board[0] = 6;
            e->board[1] = e->board[2] = e->board[7] = 7;
            e->phase = ENG_ROLL;
            e->dragon = 1;
            engine_next(e, 0);
        } else {
            e->board[5] = e->board[8] = e->board[11] = 7;
            score(e);
        }
    } else score(e);
    for (unsigned j = 1; j <= 3; ++j) {
        assert(e->marks);
        /* Fill every empty slot with train. */
        uint16_t removed = e->marks;
        uint32_t total = e->win;
        drop(e);
        e->win = total;
        e->pay = e->marks = 0;
        for (unsigned c = 0; c < 15; c += 3) {
            unsigned gaps = pop((removed >> c) & 7);
            for (unsigned i = 0; i < gaps; ++i) e->board[c+i] = 5;
        }
        if (e->dragon) engine_next(e, 0);
        else score(e);
        assert(e->pay <= 4500);
    }
}

static void test_max(void) {
    Engine e;
    static const uint32_t best[] = {106950,108150,106950,130200};
    for (unsigned m = 0; m < 4; ++m) {
        engine_init(&e, 31);
        e.mod = m;
        e.stake = 10;
        witness(&e, 1);
        e.bonus = ENG_FREE;
        for (unsigned f = 0; f < 10; ++f) witness(&e, f < (m == 1 ? 2u : 3u));
        assert(e.win == best[m]);
    }
    puts("PASS synthetic maximum award paths, including 130200 credits");
}

static void test_cycles(void) {
    Engine e;
    engine_init(&e, 0x1a24d3b5);
    unsigned tier_seen = 0, free_max = 0, choices = 0, changes = 0;
    for (unsigned i = 0; i < 300000; ++i) {
        uint8_t stake = i%10+1, mod = (i/3)%4;
        engine_spin(&e, stake, mod);
        assert(e.phase == ENG_ROLL && e.count == pop(e.tickets) && e.bonus == 0);
        uint32_t paid = e.pay;
        unsigned steps = 0;
        while (e.phase != ENG_DONE) {
            assert(++steps <= 80 && e.left+e.used <= 10 && e.fall <= 3);
            assert(e.mult <= 6 && e.mult >= 1 && e.dragon <= 5);
            assert(e.marks < 32768 && e.locked <= 15 && e.tries <= 4);
            assert(e.pay % stake == 0 && e.win == paid);
            unsigned held = 0;
            for (unsigned j = 0; j < 15; ++j) {
                assert(e.board[j] < 8 && e.cargo[j] <= 8);
                if (e.cargo[j]) ++held;
            }
            assert(held == e.locked);
            if (e.used > free_max) free_max = e.used;
            if (e.phase == ENG_CHOICE) { assert(e.count >= 3); ++choices; }
            if (e.phase == ENG_PICK) {
                assert(e.crates[0] + e.crates[1] + e.crates[2] == 6);
                assert(e.crates[0] != e.crates[1] && e.crates[0] != e.crates[2] &&
                       e.crates[1] != e.crates[2]);
            }
            Engine prev, clone;
            memcpy(&prev, &e, sizeof e);
            memcpy(&clone, &e, sizeof e);
            engine_spin(&clone, 2, 0); /* Busy start cannot replace a feature. */
            assert(!memcmp(&clone, &e, sizeof e));
            if (e.phase == ENG_PICK || e.phase == ENG_CHOICE) {
                engine_next(&clone, 255);
                assert(!memcmp(&clone, &e, sizeof e));
            }
            uint8_t choice = (e.phase == ENG_PICK) ? (i/7)%3 : (i/5)%2;
            engine_next(&e, choice);
            engine_next(&clone, choice);
            ++changes;
            assert(!memcmp(&clone, &e, sizeof e));
            if (prev.phase == ENG_HOLD && e.phase == ENG_HOLD) {
                for (unsigned j = 0; j < 15; ++j) {
                    if (prev.cargo[j]) assert(e.cargo[j] == prev.cargo[j]);
                }
                assert(e.locked == prev.locked + pop(e.marks));
                assert(e.tries == (e.marks ? (mod == 2 ? 4 : 3) : prev.tries - 1));
            }
            paid += e.pay;
        }
        assert(e.win == paid && e.win <= 13020u * stake);
        assert(e.tier <= 4);
        tier_seen |= 1u << e.tier;
    }
    assert(free_max == 10 && tier_seen == 31 && choices > 6800 && choices < 7900);
    printf("PASS 300000 paid cycles, %u deterministic step restores, %u forks, all tiers\n",
           changes, choices);
}

static void test_vectors(void) {
    static const uint32_t seed[] = {
        0x1a24d3b5, 0x767a5629, 0x8d8fb6c6, 0xdba10702, 0xdba10702,
        0xf6149231, 0xc5096fc6, 0x3b194c8e, 0xa8635799, 0x2ad5305c
    };
    static const uint8_t expected[] = {0,1,5,33,5,5,27,36,57,104};
    for (unsigned i = 0; i < 10; ++i) {
        Engine e;
        engine_init(&e, seed[i]);
        engine_spin(&e, 1, 0);
        while (e.phase != ENG_DONE) engine_next(&e, e.phase == ENG_CHOICE && (i == 4 || i >= 6));
        assert(e.win == expected[i] && e.tier == (i >= 6 ? i-5 : 0));
    }
    puts("PASS ten fixed replay vectors");
}

int main(void) {
    test_pay();
    test_drop();
    test_rng();
    test_progressives();
    test_max();
    test_vectors();
    test_cycles();
    return 0;
}
