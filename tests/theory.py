"""Independent reference model for Cinder Comet. Python 3.9+, standard library."""
from functools import lru_cache
from itertools import product
from math import comb, fsum, prod

WEIGHTS = (50, 48, 42, 38, 32, 26, 9, 11)
PAY = ((1, 2, 4), (1, 2, 5), (1, 3, 6), (2, 4, 8), (2, 5, 10), (3, 7, 15))
PATHS = ((0, 0, 0, 0, 0), (1, 1, 1, 1, 1), (2, 2, 2, 2, 2),
         (0, 1, 2, 1, 0), (2, 1, 0, 1, 2))
W, T = 6, 7
P = [w / 256 for w in WEIGHTS]


def binomial(n, p):
    return [comb(n, k) * p**k * (1 - p)**(n - k) for k in range(n+1)]


TRIGGER = sum(binomial(15, P[T])[3:])


def line(row):
    """Return highest length from the left. A pure wild prefix is worth a train."""
    for length in (5, 4, 3):
        unique = set(row[:length]) - {W}
        if T not in unique and len(unique) <= 1:
            return PAY[next(iter(unique), 5)][length-3]
    return 0


def initial_pay(free):
    # In free play condition on the first column containing a wild. All earlier
    # columns have two other cells, neither of which may be wild.
    ordinary = [p * (1 - P[W])**2 if i != W else 0 for i, p in enumerate(P)]
    lit = [1 - (1 - P[W])**3 if i == W else 0 for i in range(8)]
    cases = [[P]*5]
    if free:
        cases = [[ordinary]*c + [lit] + [P]*(4-c) for c in range(5)] + [[ordinary]*5]
    total = 0.0
    for weights in cases:
        total += fsum(prod(col[v] for col, v in zip(weights, row)) * line(row)
                      for row in product(range(8), repeat=5))
    return total * 5 * (2 if free else 1)


# Each symbol corresponds to a bitset of ordinary identities it can match.
MASK = [1 << i for i in range(6)] + [63, 0]
COLUMNS = [(tuple(MASK[s] for s in col), col.count(T),
            prod(WEIGHTS[s] for s in col)) for col in product(range(8), repeat=3)]


@lru_cache(None)
def third_cell_counts(mask, prohibit_wild):
    return sum(WEIGHTS[i] for i in range(7)
               if not (i == W and prohibit_wild) and not (MASK[i] & mask))


@lru_cache(None)
def third_column(top, middle, bottom, could_expand):
    # If the third column is the first wild column, any open path wins. To miss,
    # a column with at least one open path must therefore contain zero wilds.
    ban = bool(could_expand and (top or middle or bottom))
    a, b, c = [third_cell_counts(m, ban) for m in (top, middle, bottom)]
    t = WEIGHTS[T]
    return (a*b*c, (a*b+b*c+c*a)*t, (a+b+c)*t*t, t**3)


def joint_miss(free):
    """No line, split by ticket count. Integer counts for the first nine cells."""
    no_hit = [0]*10
    for a, ta, wa in COLUMNS:
        first = free and 63 in a
        if first:
            a = (63, 63, 63)
        for b, tb, wb in COLUMNS:
            second = free and not first and 63 in b
            if second:
                b = (63, 63, 63)
            top = (a[0] & b[0]) | (a[2] & b[1])
            bottom = (a[2] & b[2]) | (a[0] & b[1])
            mid = a[1] & b[1]
            counts = third_column(top, mid, bottom, free and not (first or second))
            for tc, wc in enumerate(counts):
                no_hit[ta + tb + tc] += wa*wb*wc
    # The last two columns can add tickets but cannot change a three-match.
    p0 = p1 = 0.0
    for n, ways in enumerate(no_hit):
        for more, prob in enumerate(binomial(6, P[T])):
            if n + more < 3:
                p0 += prob * ways / (256**9)
            else:
                p1 += prob * ways / (256**9)
    return p0, p1


def free_round(start, misses):
    @lru_cache(None)
    def visit(used, remaining):
        if not remaining or used == 10:
            return 0, 1
        a, b = visit(used+1, remaining-1)
        c, d = visit(used+1, remaining+1)
        return 1+(1-TRIGGER)*a+TRIGGER*c, misses[0]*b+misses[1]*d
    return visit(0, start)


def freight(reset):
    @lru_cache(None)
    def close(gaps, tries):
        if not gaps or not tries:
            return [float(i == 15-gaps) for i in range(16)], 0
        final, turns = [0.0]*16, 1.0
        for new, p in enumerate(binomial(gaps, 1/16)):
            counts, extra = close(gaps-new, reset if new else tries-1)
            turns += p*extra
            for i, v in enumerate(counts):
                final[i] += p*v
        return final, turns

    tickets = lengths = 0.0
    probs = [0.0]*16
    for n, p in enumerate(binomial(15, P[T])):
        if n < 3:
            continue
        p /= TRIGGER
        tickets += n*p
        counts, turns = close(15-n, reset)
        lengths += turns*p
        for i, v in enumerate(counts):
            probs[i] += p*v
    assert abs(sum(probs) - 1) < 1e-12
    held = sum(i*v for i, v in enumerate(probs))
    print(f"Freight {reset} tries. Mean locks {held:.9f}, respins {lengths:.9f}")
    print("Locks   " + " ".join(f"{v:.7f}" for v in probs[3:]))
    added_value = (200+36*2+12*3+6*5+2*8)/256
    fixed = tickets+(held-tickets)*added_value+2
    variable = 0.0
    for i, (p, low, high, step) in enumerate(zip(
            [probs[11]+probs[12], *probs[13:]], [5, 12, 25, 80],
            [12, 25, 60, 200], [32, 64, 128, 256])):
        h = TRIGGER*p
        average = low + (1-(1-h)**(step*(high-low)))/(step*h)
        variable += p*average
        print(f"Tier {i+1}. Conditional {p:.9f} per paid start {h:.9f} "
              f"1 in {1/h:.2f} mean {average:.6f}")
    print(f"Jackpot EV {variable:.8f}, freight EV {fixed+variable:.8f}")


# Tight combinatorial bounds. All non-ticket cells can be trains. An upper
# relaxation lets each line voluntarily stop early and choose a prefix.
CELLS = [[3*c+r for c, r in enumerate(path)] for path in PATHS]
MID = 7 << 6


@lru_cache(None)
def options(ticket, relaxed):
    prefixes = []
    for line_cells in CELLS:
        prefix = [(0, 0)]
        cleared = 0
        for i, pos in enumerate(line_cells):
            if ticket & (1 << pos):
                break
            cleared |= 1 << pos
            if i >= 2:
                prefix.append((PAY[5][i-2], cleared))
        prefixes.append(prefix if relaxed else [prefix[-1]])
    best = {}
    for paths in product(*prefixes):
        price = cleared = 0
        for value, removed in paths:
            price += value
            cleared |= removed
        # Only the surviving tickets matter. Ignore new tickets, since they
        # could only restrict later choices in the upper relaxation.
        moved = 0
        pending = ticket
        while pending:
            one = pending & -pending
            pending -= one
            pos = one.bit_length()-1
            below = cleared & ((7 << (3*(pos//3))) & ~(2*one-1))
            moved |= one << bin(below).count("1")
        best[moved] = max(best.get(moved, 0), price)
    return tuple(best.items())


def maximum(mults, tickets):
    @lru_cache(None)
    def value(j, mask, relaxed):
        if j == 2:
            mask &= ~MID
        return max(pay*mults[j] + (value(j+1, moved, relaxed) if pay and j < 3 else 0)
                   for moved, pay in options(mask, relaxed))
    from itertools import combinations
    masks = [sum(1 << i for i in x) for x in combinations(range(15), tickets)]
    low = max((value(0, m, False), m) for m in masks)
    high = max(value(0, m, True) for m in masks)
    print(f"{mults}, {tickets} surviving tickets. All-train witness {low[1]:04x} "
          f"pays {low[0]}, upper bound {high}")
    assert low[0] == high
    return high


if __name__ == "__main__":
    print(f"Trigger {TRIGGER:.10f}, expansion {1-(1-P[W])**15:.10f}")
    print(f"Initial line sums {initial_pay(False):.10f} base, {initial_pay(True):.10f} free")
    m, f = joint_miss(False), joint_miss(True)
    print(f"Base hit {1-sum(m):.10f}, free hit {1-sum(f):.10f}, "
          f"freight policy hit {1-m[0]:.10f}")
    for start in (5, 7):
        expected, no_pay = free_round(start, f)
        print(f"Free {start} spins. Mean {expected:.10f}, zero payout {no_pay:.10f}, "
              f"policy hit {1-m[0]-m[1]*no_pay:.10f}")
    for r in (3, 4):
        freight(r)
    for heat in (0, 1):
        base = (1, 2+heat, 3+heat, 4+heat)
        free = (2, 3+heat, 4+heat, 5+heat)
        assert maximum(base, 3) == (555, 720)[heat]
        # Three raw tickets can lose at most two under the first wild expansion.
        assert maximum(free, 1) == (930, 1125)[heat]
