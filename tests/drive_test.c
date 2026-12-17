/* Host-only. Link the production banked engine and Drive modules. */
#include "drive.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void vectors(void) {
    static const struct {
        uint32_t seed, final;
        unsigned earned, falls, jackpot, gross;
    } cases[] = {
        {0xb7d8a640u,0x4ede604cu,1,3,0,15},
        {0x5ee14e5eu,0xd8dcfc8bu,3,2,0,20},
        {0x9b5041d0u,0xd9c45559u,1,0,0,0},
        {0x6b10a755u,0xd9998631u,1,6,0,30},
        {0x822607f2u,0x91b6fbb9u,1,7,1,190}
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        for (unsigned k = 1; k <= 10; ++k) {
            Engine e;
            Drive d = {0};
            engine_init(&e,cases[i].seed);
            d.scales = DRIVE_LIMIT-1;
            d.charge = d.scales*k;
            drive_spin(&e,&d,k);
            assert(d.earned == cases[i].earned);
            while (e.phase != ENG_DONE) drive_next(&e,&d,0);
            assert(!d.active && d.stake == k && e.stake == k);
            assert(d.scales == cases[i].earned-1 && d.charge == k*d.scales);
            assert(d.falls == cases[i].falls && d.jackpot == cases[i].jackpot);
            assert(e.rng == cases[i].final && e.win == cases[i].gross*k);
        }
    }
    puts("PASS Drive replay seeds, all stakes, jackpot boundary, overflow carry");
}

static void crosscheck(void) {
    /* For the same visible expanded board, Classic and Drive must always
       agree on path masks and credits. Vary every row of every reel. */
    Engine a, b;
    Drive d = {0};
    unsigned x = 41;
    engine_init(&a,71);
    d.active = 1;
    d.stake = a.stake = 10;
    for (unsigned c = 1; c <= 5; ++c) {
        for (unsigned i = 0; i < 20000; ++i) {
            a.left = c-1;
            a.used = 6-c;
            a.phase = ENG_ROLL;
            a.bonus = ENG_DRIVE;
            a.mult = 1 + i%DRIVE_CAP;
            a.dragon = c;
            a.marks = a.pay = 0;
            a.win = 65400;
            for (unsigned j = 0; j < 15; ++j) {
                x = x*1664525u+1013904223u;
                a.board[j] = (x >> 24) % 6;
            }
            b = a;
            drive_next(&a,&d,0);
            engine_next(&b,0);
            assert(a.phase == ENG_EXPAND && b.phase == ENG_EXPAND);
            assert(a.win == b.win && a.pay == b.pay && a.marks == b.marks);
            assert(!memcmp(a.board,b.board,15));
        }
    }
    puts("PASS 100000 expanded boards scored against original bank");
}

static void ceilings(void) {
    Engine e;
    Drive d = {0};
    engine_init(&e,77);
    d.active = 1;
    d.stake = e.stake = 10;
    d.falls = DRIVE_GOAL;
    e.phase = ENG_ROLL;
    e.bonus = ENG_DRIVE;
    e.used = 5;
    e.mult = DRIVE_CAP;
    e.dragon = 1;
    memset(e.board,5,15);
    e.win = 65000;
    drive_next(&e,&d,0);
    assert(e.pay == 6000 && e.win == 71000 && e.marks == 32767);
    drive_next(&e,&d,0);
    assert(e.mult == DRIVE_CAP && d.falls == DRIVE_GOAL+1);
    e.marks = 0;
    uint32_t before = e.win;
    drive_next(&e,&d,0);
    assert(!d.active && d.jackpot && !e.tier && e.prize == DRIVE_POT*10);
    assert(e.win == before+DRIVE_POT*10 && e.phase == ENG_DONE);
    drive_next(&e,&d,0);
    assert(e.win == before+DRIVE_POT*10);
    puts("PASS maximum single step, 32-bit carry, multiplier cap, secret prize exactly once");
}

static void stake_switch(void) {
    for (unsigned a = 1; a <= 10; ++a) {
        for (unsigned b = 1; b <= 10; ++b) {
            Engine e;
            Drive d = {0};
            engine_init(&e,0x5ee14e5eu);
            d.scales = DRIVE_LIMIT-1;
            d.charge = d.scales*a;
            drive_spin(&e,&d,b);
            while (!d.active) {
                assert(e.phase != ENG_DONE);
                drive_next(&e,&d,0);
            }
            assert(d.stake == ((DRIVE_LIMIT-1)*a+b)/DRIVE_LIMIT);
            assert(d.scales == 2 && d.charge == b*2);
            assert(e.stake == b);
            unsigned fixed = e.win;
            while (e.phase != ENG_DONE) drive_next(&e,&d,0);
            assert((e.win-fixed)%d.stake == 0);
        }
    }
    puts("PASS 100 stake switches, weighted fuel and surplus valuation");
}

static void long_run(void) {
    Engine e;
    Drive d = {0};
    unsigned launches = 0, secret = 0, scales = 0, forks = 0, restores = 0;
    engine_init(&e,0x278bb159u);
    for (unsigned i = 0; i < 400000; ++i) {
        unsigned k = 1 + (i/3)%10;
        Engine original;
        memcpy(&original,&e,sizeof e);
        unsigned old = d.scales, old_charge = d.charge;
        unsigned seen = 0, rolls = 0, expand = 0;
        drive_spin(&e,&d,k);
        engine_spin(&original,k,0);
        assert(!memcmp(&original,&e,sizeof e));
        for (unsigned j = 0; j < 15; ++j) seen += e.board[j] == ENG_WILD;
        if (e.count >= 3) seen = 0;
        assert(d.earned == seen && d.scales == old+seen && d.charge == old_charge+k*seen);
        scales += seen;
        unsigned steps = 0, gross = e.pay;
        while (e.phase != ENG_DONE) {
            assert(++steps <= 80);
            if (e.phase == ENG_CHOICE) {
                assert(!d.earned && !d.active);
                ++forks;
            }
            if (d.active) {
                assert(e.bonus == ENG_DRIVE && e.used+e.left == DRIVE_SPINS);
                assert(e.used >= 1 && e.used <= DRIVE_SPINS);
                assert(!e.count && !e.tickets && !e.tier);
                assert(e.mult == (d.falls >= DRIVE_CAP ? DRIVE_CAP : d.falls+1));
                assert(e.fall <= 3 && d.falls <= 15);
                assert(e.pay <= 6000 && e.pay%d.stake == 0);
                if (e.phase == ENG_ROLL) {
                    assert(e.used == ++rolls && !e.pay && e.dragon == 6-rolls);
                    assert(e.board[3*e.left+1] == ENG_WILD);
                } else if (e.phase == ENG_EXPAND) {
                    assert(++expand == rolls && e.dragon == 6-rolls);
                    for (unsigned j = 0; j < 3; ++j) assert(e.board[3*e.left+j] == ENG_WILD);
                } else assert(e.phase == ENG_FALL);
            }
            uint8_t choice = e.phase == ENG_PICK ? i%3 : i%2;
            Engine copy;
            Drive loaded;
            memcpy(&copy,&e,sizeof e);
            memcpy(&loaded,&d,sizeof d);
            drive_spin(&copy,&loaded,3);
            assert(!memcmp(&copy,&e,sizeof e) && !memcmp(&loaded,&d,sizeof d));
            drive_next(&e,&d,choice);
            drive_next(&copy,&loaded,choice);
            ++restores;
            assert(!memcmp(&copy,&e,sizeof e) && !memcmp(&loaded,&d,sizeof d));
            gross += e.pay;
            assert(e.win == gross);
            if (original.phase != ENG_DONE) {
                engine_next(&original,choice);
                if (e.bonus != ENG_DRIVE) assert(!memcmp(&e,&original,sizeof e));
                else assert(original.phase == ENG_DONE && original.win == e.win);
            }
        }
        assert(!d.active && d.scales < DRIVE_LIMIT);
        assert(d.charge >= d.scales && d.charge <= d.scales*10);
        if (e.bonus == ENG_DRIVE) {
            ++launches;
            assert(rolls == 5 && expand == 5 && d.jackpot == (d.falls >= DRIVE_GOAL));
            assert(e.prize == d.jackpot*DRIVE_POT*d.stake);
            assert(e.clock == original.clock && !memcmp(e.jp,original.jp,sizeof e.jp));
            secret += d.jackpot;
        } else assert(!rolls && !d.jackpot && !d.stake);
    }
    assert(scales == launches*DRIVE_LIMIT + d.scales);
    assert(launches > 4500 && launches < 5700 && secret > 30 && secret < 135);
    printf("PASS 400000 paid starts, %u serialized replays, %u junctions, %u launches, %u jackpots\n",
           restores,forks,launches,secret);
}

int main(void) {
    vectors();
    crosscheck();
    ceilings();
    stake_switch();
    long_run();
    return 0;
}
