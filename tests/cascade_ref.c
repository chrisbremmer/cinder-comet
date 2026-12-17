/* Independent stochastic cross-check. This deliberately shares no code or RNG
 * with the game. Use with tests/theory.py to estimate the dependent falls. */
#include <stdint.h>
#include <stdio.h>
#include <math.h>

#define ROLLS 20000000u
static uint64_t cursor = 0xcafeee;

static unsigned sample(void) {
    /* SplitMix64 output, top byte. Ordinary IDs are represented as one-hot
       masks. A ticket matches nothing, a wild matches every ID. */
    uint64_t x = (cursor += UINT64_C(0x9e3779b97f4a7c15));
    x = (x ^ (x >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    x = (x ^ (x >> 27)) * UINT64_C(0x94d049bb133111eb);
    unsigned u = (unsigned)((x ^ (x >> 31)) >> 56);
    if (u < 50) return 1;
    if (u < 98) return 2;
    if (u < 140) return 4;
    if (u < 178) return 8;
    if (u < 210) return 16;
    if (u < 236) return 32;
    if (u < 245) return 63;
    return 0;
}

static unsigned play(unsigned free_game, uint64_t *sums, uint64_t *hits) {
    static const char lines[5][6] = {"00000","11111","22222","01210","21012"};
    static const unsigned prices[3][6] = {{1,1,1,2,2,3},{2,2,3,4,5,7},{4,5,6,8,10,15}};
    unsigned board[3][5], lit = 5, falls = 0;
    for (unsigned y = 0; y < 3; ++y) for (unsigned x = 0; x < 5; ++x) {
        board[y][x] = sample();
        if (free_game && board[y][x] == 63 && x < lit) lit = x;
    }
    for (unsigned step = 0; step < 4; ++step) {
        if (lit < 5) board[0][lit] = board[1][lit] = board[2][lit] = 63;
        unsigned remove[3][5] = {{0}}, pay = 0;
        for (unsigned i = 0; i < 5; ++i) {
            unsigned mask = 63, width = 0;
            while (width < 5) {
                unsigned next = mask & board[lines[i][width]-'0'][width];
                if (!next) break;
                mask = next;
                ++width;
            }
            if (width < 3) continue;
            unsigned id = 0;
            while (mask >>= 1) ++id;
            pay += prices[width-3][id];
            for (unsigned x = 0; x < width; ++x) remove[lines[i][x]-'0'][x] = 1;
        }
        if (!pay) break;
        ++hits[step];
        pay *= step + 1 + free_game;
        if (step) falls += pay;
        sums[step] += pay;
        if (step == 3) break;
        for (unsigned x = 0; x < 5; ++x) {
            unsigned keep[3], count = 0;
            for (unsigned y = 0; y < 3; ++y)
                if (!remove[y][x]) keep[count++] = board[y][x];
            for (unsigned y = 0; y < 3; ++y)
                board[y][x] = y < 3-count ? sample() : keep[y+count-3];
        }
        lit = step == 1 ? 2 : 5;
    }
    return falls;
}

int main(void) {
    for (unsigned f = 0; f <= 1; ++f) {
        uint64_t sums[4] = {0}, hits[4] = {0}, s = 0, sq = 0;
        for (unsigned i = 0; i < ROLLS; ++i) {
            unsigned v = play(f, sums, hits);
            s += v;
            sq += (uint64_t)v * v;
        }
        const double n = ROLLS, m = s/n;
        printf("%s  %u rolls\n", f ? "Free" : "Base", ROLLS);
        for (unsigned i = 0; i < 4; ++i)
            printf("  step %d  EV %.9f  hit %.9f\n", i, sums[i]/n, hits[i]/n);
        printf("  falls %.9f  standard error %.9f\n", m, sqrt((sq/n-m*m)/n));
    }
    return 0;
}
