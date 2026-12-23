/* The packing of N2O's level files and pictures (tools/pack.py, which has the
 * format), as the game's own packer did it: the same bytes come out.
 *
 * It is greedy.  At each place it takes what saves most (the bytes made less
 * the bytes it takes), the first of these in case of a tie: a run of rising
 * words, of rising bytes, of a byte, of a word, a copy of 3 bytes, a short
 * copy, a long one; and a literal byte if nothing saves any.
 */
#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t length, distance;
} Match;

static size_t same(const uint8_t *a, const uint8_t *b, size_t limit) {
    size_t n = 0;

    while (n < limit && a[n] == b[n]) {
        n++;
    }
    return n;
}

/* The longest copy of what is at `at` from at most `window` back, in at most
 * `most` bytes: the oldest of the longest.  With `even`, one at an even offset
 * in the window goes before those at an odd one. */
static Match find(const uint8_t *data, size_t at, size_t size, size_t window, size_t most, int even) {
    Match best = {0, 0};
    size_t start = at > window ? at - window : 0, found = 0, from;

    if (most > size - at) {
        most = size - at;
    }
    for (from = start; from + 3 <= at; from++) {
        size_t n = same(data + from, data + at, most);

        if (n > best.length || (even && n == best.length && !((from - start) & 1) && ((found - start) & 1))) {
            best.length = n;
            best.distance = at - from;
            found = from;
        }
    }
    return best;
}

/* The packed bytes' number; `out` needs size + size / 63 + 2. */
size_t pack(const uint8_t *data, size_t size, uint8_t *out) {
    size_t at = 0, o = 0, literal = 0;

    while (at < size) {
        size_t left = size - at, n, gain = 0, made = 0, k;
        uint8_t code[3];
        int codes = 0;
        const uint8_t *p = data + at;
        Match m;

#define TAKE(length, cost, a, b, c)                                                                                    \
    if ((length) > (size_t)(cost) && (length) - (cost) > gain) {                                                       \
        gain = (length) - (cost);                                                                                      \
        made = length;                                                                                                 \
        codes = cost;                                                                                                  \
        code[0] = (uint8_t)(a);                                                                                        \
        code[1] = (uint8_t)(b);                                                                                        \
        code[2] = (uint8_t)(c);                                                                                        \
    }
        if (at >= 4) {
            uint16_t was = p[-4] | p[-3] << 8, now = p[-2] | p[-1] << 8, step = now - was;

            for (n = 0; n < 17 && 2 * n + 1 < left; n++) {
                now += step;
                if ((p[2 * n] | p[2 * n + 1] << 8) != now) {
                    break;
                }
            }
            if (n >= 2) {
                TAKE(2 * n, 1, 0x50 | (n - 2), 0, 0)
            }
        }
        if (at >= 2) {
            uint8_t now = p[-1], step = p[-1] - p[-2];

            for (n = 0; n < 18 && n < left && p[n] == (uint8_t)(now + step); n++) {
                now += step;
            }
            if (n >= 3) {
                TAKE(n, 1, 0x40 | (n - 3), 0, 0)
            }
        }
        if (at >= 1) {
            for (n = 0; n < 18 && n < left && p[n] == p[-1]; n++) {
            }
            if (n >= 3) {
                TAKE(n, 1, 0x60 | (n - 3), 0, 0)
            }
        }
        if (at >= 2) {
            for (n = 0; n < 34 && n < left && p[n] == p[(ptrdiff_t)n - 2]; n++) {
            }
            n /= 2;
            if (n >= 2) {
                TAKE(2 * n, 1, 0x70 | (n - 2), 0, 0)
            }
        }
        m = find(data, at, size, 66, 3, 0);
        if (m.length == 3) {
            TAKE(3, 1, 0x80 | (m.distance - 3), 0, 0)
        }
        m = find(data, at, size, 1026, 11, 1);
        if (m.length >= 4) {
            TAKE(m.length, 2, 0xC0 | (m.length - 4) << 2 | (m.distance - 3) >> 8, m.distance - 3, 0)
        }
        m = find(data, at, size, 8194, 260, 1);
        if (m.length >= 5) {
            TAKE(m.length, 3, 0xE0 | (m.distance - 3) >> 8, m.distance - 3, m.length - 5)
        }
        if (gain == 0) {
            if (literal == 0 || out[literal - 1] == 0x3F) {
                literal = ++o;
                out[literal - 1] = 0;
            }
            out[literal - 1]++;
            out[o++] = *p;
            at++;
            continue;
        }
        literal = 0;
        for (k = 0; k < (size_t)codes; k++) {
            out[o++] = code[k];
        }
        at += made;
    }
    out[o++] = 0;
    return o;
}
