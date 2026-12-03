/*
 * Branches on a value's sign or on its being zero, straight after the
 * instruction that made the value.
 *
 * The compiler leaves out a compare with zero when the instruction before
 * it has already set the flags, and uses a shorter test when one will do.
 * Which flags that instruction left right depends on what it was:
 *
 *   - a load or a store clears V, as the compare would, so any signed
 *     condition can follow it;
 *   - an addition sets V from the sum. $7fff + 1 is negative with V set, and
 *     "less than" tests N and V together, so the compare has to stay (or a
 *     test that clears V has to take its place);
 *   - a right shift leaves V as something earlier left it;
 *   - nothing but the compare clears C, which the unsigned conditions test.
 *
 * Each function classifies a value just loaded, stored, added, shifted or
 * returned as negative, zero or positive. The expected answers come from
 * 32-bit arithmetic, which takes none of these paths. The operands come
 * from volatile arrays so that nothing folds, and include every overflow
 * edge.
 */
#include <stdio.h>
#include <stdint.h>

#define NOINLINE __attribute__((noinline))

static volatile int16_t sink16;
static volatile int8_t sink8;

/* -1, 0 or 1. */
static int cls(int32_t v) { return v < 0 ? -1 : v > 0; }

static int NOINLINE load16(const int16_t *p)
{
    int16_t v = *p;
    if (v < 0) return -1;
    if (v > 0) return 1;
    return 0;
}

static int NOINLINE store16(int16_t *p, int16_t v)
{
    *p = v;
    if (v <= 0) return v < 0 ? -1 : 0;
    return 1;
}

static int NOINLINE add16(int16_t x, int16_t y)
{
    int16_t s = (int16_t)((uint16_t)x + (uint16_t)y);
    sink16 = s;
    if (s < 0) return -1;
    if (s > 0) return 1;
    return 0;
}

static int NOINLINE add16_ge(int16_t x, int16_t y)
{
    int16_t s = (int16_t)((uint16_t)x + (uint16_t)y);
    if (s >= 0) return s == 0 ? 0 : 1;
    return -1;
}

static int NOINLINE sub16(int16_t x, int16_t y)
{
    int16_t s = (int16_t)((uint16_t)x - (uint16_t)y);
    if (s > 0) return 1;
    if (s < 0) return -1;
    return 0;
}

static int NOINLINE load8(const int8_t *p)
{
    int8_t v = *p;
    if (v < 0) return -1;
    if (v > 0) return 1;
    return 0;
}

static int NOINLINE add8(int8_t x, int8_t y)
{
    int8_t s = (int8_t)((uint8_t)x + (uint8_t)y);
    sink8 = s;
    if (s < 0) return -1;
    if (s > 0) return 1;
    return 0;
}

/* An overflowing add, then a shift whose result is tested: the shift leaves
 * V as the add set it. */
static int NOINLINE add_then_shift8(int8_t x, int8_t y, uint8_t z)
{
    int8_t s = (int8_t)((uint8_t)x + (uint8_t)y);
    int8_t h;
    sink8 = s;
    h = (int8_t)(z >> 1);
    if (h >= 0) return h == 0 ? 0 : 1;
    return -1;
}

/* A byte widened with a zero, tested as a word. */
static int NOINLINE masked(uint8_t b, uint8_t mask)
{
    uint16_t w = (uint8_t)(b & mask);
    sink16 = (int16_t)w;
    return w ? 1 : 0;
}

static int NOINLINE masked_sign(uint8_t b)
{
    int16_t w = (uint8_t)(b & 0x80);
    sink16 = w;
    if (w < 0) return -1;
    return w ? 1 : 0;
}

/* A pointer returned in X and tested, with and without a later use. */
static char cell[2];

static char *NOINLINE pick(uint8_t k) { return k ? cell + k - 1 : 0; }

static int NOINLINE returned(uint8_t k)
{
    char *p = pick(k);
    if (!p) return 0;
    return 1;
}

static int NOINLINE returned_used(uint8_t k)
{
    char *p = pick(k);
    if (p) *p = 1;
    return p != 0;
}

/* A 32-bit value against a narrower one that is sign-extended. */
static int NOINLINE eq32_16(int32_t a, int16_t b) { return a == b; }
static int NOINLINE gt32_8(int32_t a, int8_t b) { return a > b; }
static int NOINLINE sign32(const int32_t *p)
{
    int32_t v = *p;
    if (v < 0) return -1;
    if (v > 0) return 1;
    return 0;
}

/* Counting down to zero, by byte and by word. */
static unsigned NOINLINE count8(uint8_t n)
{
    unsigned c = 0;
    while (n--) c++;
    return c;
}

static unsigned NOINLINE count16(uint16_t n, uint16_t step)
{
    unsigned c = 0;
    for (; n; n -= step) c++;
    return c;
}

static int fails;

static void expect(const char *what, long a, long b, int got, int want)
{
    if (got == want)
        return;
    printf("FAIL %s(%ld, %ld) = %d, expected %d\n", what, a, b, got, want);
    fails++;
}

int main(void)
{
    static volatile int16_t w[] = {
        -32768, -32767, -256, -255, -129, -128, -1, 0, 1, 127, 128, 255, 256, 32766, 32767
    };
    static volatile int8_t b[] = { -128, -127, -2, -1, 0, 1, 2, 126, 127 };
    static volatile int32_t l[] = {
        -2147483647L - 1, -65537L, -65536L, -32769L, -32768L, -129L, -128L, -1L, 0L,
        1L, 127L, 128L, 32767L, 32768L, 65535L, 65536L, 2147483647L
    };
    const unsigned nw = sizeof(w) / sizeof(w[0]);
    const unsigned nb = sizeof(b) / sizeof(b[0]);
    const unsigned nl = sizeof(l) / sizeof(l[0]);
    unsigned i, j;

    for (i = 0; i < nw; i++) {
        int16_t x = w[i], t;
        expect("load16", x, 0, load16(&x), cls(x));
        expect("store16", x, 0, store16(&t, x), cls(x));
        if (t != x) { printf("FAIL store16 stored %d for %d\n", t, x); fails++; }
        for (j = 0; j < nw; j++) {
            int16_t y = w[j];
            expect("add16", x, y, add16(x, y), cls((int16_t)((int32_t)x + y)));
            expect("add16_ge", x, y, add16_ge(x, y), cls((int16_t)((int32_t)x + y)));
            expect("sub16", x, y, sub16(x, y), cls((int16_t)((int32_t)x - y)));
        }
    }
    for (i = 0; i < nb; i++) {
        int8_t x = b[i];
        expect("load8", x, 0, load8(&x), cls(x));
        for (j = 0; j < nb; j++) {
            int8_t y = b[j];
            expect("add8", x, y, add8(x, y), cls((int8_t)((int32_t)x + y)));
            expect("add_then_shift8", x, y, add_then_shift8(x, y, (uint8_t)y), cls((uint8_t)y >> 1));
        }
        expect("masked", (uint8_t)x, 2, masked((uint8_t)x, 2), ((uint8_t)x & 2) != 0);
        expect("masked", (uint8_t)x, 0x80, masked((uint8_t)x, 0x80), ((uint8_t)x & 0x80) != 0);
        expect("masked_sign", (uint8_t)x, 0, masked_sign((uint8_t)x), ((uint8_t)x & 0x80) != 0);
    }
    for (i = 0; i < 3; i++) {
        cell[0] = cell[1] = 0;
        expect("returned", i, 0, returned((uint8_t)i), i != 0);
        expect("returned_used", i, 0, returned_used((uint8_t)i), i != 0);
        if (i && cell[i - 1] != 1) { printf("FAIL returned_used(%u) did not store\n", i); fails++; }
    }
    for (i = 0; i < nl; i++) {
        int32_t a = l[i];
        expect("sign32", a, 0, sign32(&a), cls(a));
        for (j = 0; j < nw; j++)
            expect("eq32_16", a, w[j], eq32_16(a, w[j]), a == (int32_t)w[j]);
        for (j = 0; j < nb; j++)
            expect("gt32_8", a, b[j], gt32_8(a, b[j]), a > (int32_t)b[j]);
    }
    expect("count8", 0, 0, (int)count8(0), 0);
    expect("count8", 1, 0, (int)count8(1), 1);
    expect("count8", 255, 0, (int)count8(255), 255);
    expect("count16", 0, 1, (int)count16(0, 1), 0);
    expect("count16", 300, 1, (int)count16(300, 1), 300);
    expect("count16", 0x8000, 0x4000, (int)count16(0x8000, 0x4000), 2);

    if (fails) {
        printf("%d check(s) failed\n", fails);
        return 1;
    }
    printf("compare with zero: all correct\n");
    return 0;
}
