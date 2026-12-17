#include "drive.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

typedef unsigned long long Count;

/* Conditional on a fresh walking column, the remaining cells are independent.
 * Return the expected sum of landing line prices before the multiplier. */
static double landing_mean(unsigned column) {
    static const unsigned weights[6] = {54,52,46,42,35,27};
    uint8_t prices[18];
    engine_table(prices);
    double total = 0;
    for (unsigned i = 0; i < 6; ++i) {
        double q = weights[i]/256.0;
        for (unsigned n = 3; n <= 5; ++n) {
            double p = pow(q,n-(column<=n));
            if (n<5) p -= pow(q,n+1-(column<=n+1));
            total += prices[3*i+n-3]*p;
        }
    }
    return 5*total;
}

static void run(unsigned n, unsigned route, unsigned seed) {
    Engine e;
    Drive d = {0};
    engine_init(&e, seed);
    unsigned histogram[16] = {0}, launches = 0, jackpots = 0, scales = 0, max = 0;
    unsigned hits = 0, gain = 0, triggers = 0, first = 0, secret = 0;
    Count base = 0, bonus = 0, secret_pay = 0, sq = 0, falls = 0, line[5] = {0};
    for (unsigned i = 0; i < n; ++i) {
        drive_spin(&e, &d, 1);
        base += e.pay;
        scales += d.earned;
        unsigned steps = 0;
        while (e.phase != ENG_DONE) {
            assert(++steps <= 80);
            if (e.phase == ENG_CHOICE) ++triggers;
            drive_next(&e, &d, e.phase == ENG_CHOICE ? route : 0);
            if (e.bonus == ENG_DRIVE) {
                if (e.phase == ENG_EXPAND) line[e.dragon-1] += e.pay/e.mult;
                if (d.jackpot) secret_pay += e.pay;
                else bonus += e.pay;
            } else base += e.pay;
        }
        if (e.bonus == ENG_DRIVE) {
            if (!launches) first = i+1;
            ++launches;
            ++histogram[d.falls];
            falls += d.falls;
            if (d.jackpot) {
                if (!jackpots) secret = i+1;
                ++jackpots;
            }
        }
        hits += !!e.win;
        gain += e.win > 1;
        if (e.win > max) max = e.win;
        sq += (Count)e.win*e.win;
    }
    double ev = (base+bonus+secret_pay)/(double)n;
    printf("route %u starts %u seed 0x%08x\n",route,n,seed);
    printf("Classic %.8f, Drive %.8f, jackpot %.8f, total %.8f SD %.6f max %u\n",
           base/(double)n,bonus/(double)n,secret_pay/(double)n,ev,sqrt(sq/(double)n-ev*ev),max);
    printf("hit %.6f, profit %.6f, junctions %u, scales %u, launches %u, jackpots %u\n",
           hits/(double)n,gain/(double)n,triggers,scales,launches,jackpots);
    printf("mean interval %.4f, mean extra return %.4f, mean falls %.4f, first launch %u first jackpot %u\n",
           launches ? n/(double)launches : 0,launches ? (bonus+secret_pay)/(double)launches : 0,
           launches ? falls/(double)launches : 0,first,secret);
    printf("falls 0..15");
    for(unsigned j=0;j<=15;++j) printf(" %u",histogram[j]);
    putchar('\n');
    if (launches) {
        for (unsigned c = 5; c; --c)
            printf("column %u raw landing EV %.6f, observed %.6f\n",
                   c,landing_mean(c),line[c-1]/(double)launches);
    }
    assert(scales == launches*DRIVE_LIMIT + d.scales);
}

/* Reproduce a nearly full meter on a fresh host profile. */
static int vectors(void) {
    unsigned seen = 0;
    for (unsigned n = 0; n < 100000; ++n) {
        unsigned seed = 0x19a12c87u + n*0x9e3779b9u;
        Engine e;
        Drive d = {0};
        d.charge = d.scales = DRIVE_LIMIT-1;
        engine_init(&e,seed);
        drive_spin(&e,&d,1);
        if (!d.earned) continue;
        while (e.phase != ENG_DONE) drive_next(&e,&d,0);
        assert(e.bonus == ENG_DRIVE);
        unsigned flag = !e.win ? 1 : d.jackpot ? 2 : d.falls == DRIVE_GOAL-1 ? 4 :
                        d.earned > 1 ? 8 : 16;
        if (!(seen & flag)) {
            printf("seed 0x%08x fuel %u stake 1 earned %u falls %u jackpot %u gross %u final RNG 0x%08x\n",
                   seed,DRIVE_LIMIT-1,d.earned,d.falls,d.jackpot,(unsigned)e.win,(unsigned)e.rng);
            seen |= flag;
        }
        if (seen == 31) return 0;
    }
    return 1;
}

int main(int argc,char **argv) {
    if (argc == 2 && !strcmp(argv[1],"--seeds")) return vectors();
    unsigned n = argc > 1 ? strtoul(argv[1],NULL,0) : 5000000;
    unsigned seed = argc > 2 ? strtoul(argv[2],NULL,0) : 0x1234abcd;
    if(!n || n > 100000000) return 2;
    run(n,0,seed);
    run(n,1,seed);
    return 0;
}
