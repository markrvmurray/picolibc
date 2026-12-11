/*
 * A long and a long long shifted by a constant.
 *
 * The compiler works out some of these in line: a shift by one bit is a
 * chain of word shifts joined by the carry, each word loaded, shifted and
 * stored in turn, and a long long shifted by a whole number of bytes is
 * its bytes moved. Every other shift is a call to the library, which
 * shifts a bit at a time in a loop.
 *
 * Each constant shift here is checked against the same shift by an amount
 * read from a volatile, which the compiler cannot see and so leaves to the
 * library. The shapes differ in where the value comes from and goes to,
 * which is what decides the order of the loads and stores: an argument
 * returned, a value shifted where it lies, one read through one pointer
 * and written through another, and one made by an addition and added to
 * afterwards.
 *
 * The sums are here because the same reordering applies to a 64-bit
 * addition: each word of the operands is read as it is needed, with the
 * carry held across the store of the word before.
 */
#include <stdio.h>
#include <stdint.h>

#define NOINLINE __attribute__((noinline))

static volatile int one = 1;
static int          fails;

static const uint32_t longs[] = {
    0x00000000UL, 0x00000001UL, 0x00000002UL, 0x00000080UL, 0x000000FFUL, 0x00000100UL,
    0x00007FFFUL, 0x00008000UL, 0x0000FFFFUL, 0x00010000UL, 0x7FFFFFFFUL, 0x80000000UL,
    0xFFFFFFFFUL, 0x12345678UL, 0xA5A5A5A5UL, 0x00FF00FFUL, 0x80808080UL, 0xC0000001UL,
    0x00018000UL, 0xFFFE7FFFUL,
};

static const uint64_t quads[] = {
    0x0000000000000000ULL, 0x0000000000000001ULL, 0x0000000000000080ULL, 0x0000000000008000ULL,
    0x0000000080000000ULL, 0x0000008000000000ULL, 0x0000800000000000ULL, 0x8000000000000000ULL,
    0x7FFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL, 0x0123456789ABCDEFULL, 0xFEDCBA9876543210ULL,
    0xA5A5A5A5A5A5A5A5ULL, 0x00FF00FF00FF00FFULL, 0x8080808080808080ULL, 0xC000000000000001ULL,
    0x0000000180008000ULL, 0xFFFFFFFE7FFF7FFFULL, 0x00000000FFFFFFFFULL, 0xFFFFFFFF00000000ULL,
};

/* An argument shifted and returned. */
static NOINLINE uint32_t
left32(uint32_t x)
{
    return x << 1;
}
static NOINLINE uint32_t
right32(uint32_t x)
{
    return x >> 1;
}
static NOINLINE int32_t
signed32(int32_t x)
{
    return x >> 1;
}
static NOINLINE uint64_t
left64(uint64_t x)
{
    return x << 1;
}
static NOINLINE uint64_t
right64(uint64_t x)
{
    return x >> 1;
}
static NOINLINE int64_t
signed64(int64_t x)
{
    return x >> 1;
}

/* Shifted where it lies. */
static NOINLINE void
left32_in_place(uint32_t *p)
{
    *p <<= 1;
}
static NOINLINE void
signed32_in_place(int32_t *p)
{
    *p >>= 1;
}
static NOINLINE void
left64_in_place(uint64_t *p)
{
    *p <<= 1;
}
static NOINLINE void
right64_in_place(uint64_t *p)
{
    *p >>= 1;
}

/*
 * Read through one pointer and written through another. The two may be
 * the same, and are in one of the calls: every word has to be read before
 * the word that shares its place is written.
 */
static NOINLINE void
left64_across(uint64_t *to, const uint64_t *from)
{
    *to = *from << 1;
}
static NOINLINE void
right64_across(uint64_t *to, const uint64_t *from)
{
    *to = *from >> 1;
}

/* Between an addition and another: nothing is loaded or stored. */
static NOINLINE uint32_t
left32_between(uint32_t x, uint32_t y)
{
    return ((x + y) << 1) + y;
}
static NOINLINE uint64_t
right64_between(uint64_t x, uint64_t y)
{
    return ((x + y) >> 1) + y;
}

/* Two bits: one bit, twice. */
static NOINLINE uint64_t
left64_twice(uint64_t x)
{
    x <<= 1;
    return x << 1;
}

/* A whole number of bytes. */
static NOINLINE uint64_t
left64_bytes(uint64_t x, int which)
{
    switch (which) {
    case 0:
        return x << 8;
    case 1:
        return x << 24;
    case 2:
        return x << 40;
    default:
        return x << 56;
    }
}
static NOINLINE uint64_t
right64_bytes(uint64_t x, int which)
{
    switch (which) {
    case 0:
        return x >> 8;
    case 1:
        return x >> 24;
    case 2:
        return x >> 40;
    default:
        return x >> 56;
    }
}
static NOINLINE int64_t
signed64_bytes(int64_t x, int which)
{
    switch (which) {
    case 0:
        return x >> 8;
    case 1:
        return x >> 24;
    case 2:
        return x >> 40;
    default:
        return x >> 56;
    }
}

/* A sum of two arguments, and one kept where an operand was. */
static NOINLINE uint64_t
sum64(uint64_t a, uint64_t b)
{
    return a + b;
}
static NOINLINE void
sum64_in_place(uint64_t *p, const uint64_t *q)
{
    *p += *q;
}

#define CHECK(got, want)                                                        \
    do {                                                                        \
        if ((got) != (want)) {                                                  \
            printf("line %d, value %u: %s\n", __LINE__, i, #got);               \
            fails++;                                                            \
        }                                                                       \
    } while (0)

int
main(void)
{
    static const int amounts[] = { 8, 24, 40, 56 };
    unsigned         i, k;

    for (i = 0; i < sizeof(longs) / sizeof(longs[0]); i++) {
        uint32_t u = longs[i], w;
        int32_t  s = (int32_t)u, sw;

        CHECK(left32(u), u << one);
        CHECK(right32(u), u >> one);
        CHECK(signed32(s), s >> one);

        w = u;
        left32_in_place(&w);
        CHECK(w, u << one);
        sw = s;
        signed32_in_place(&sw);
        CHECK(sw, s >> one);

        CHECK(left32_between(u, 0x00018001UL), ((u + 0x00018001UL) << one) + 0x00018001UL);
    }

    for (i = 0; i < sizeof(quads) / sizeof(quads[0]); i++) {
        uint64_t u = quads[i], w, from;
        int64_t  s = (int64_t)u;

        CHECK(left64(u), u << one);
        CHECK(right64(u), u >> one);
        CHECK(signed64(s), s >> one);

        w = u;
        left64_in_place(&w);
        CHECK(w, u << one);
        w = u;
        right64_in_place(&w);
        CHECK(w, u >> one);

        from = u;
        w = 0;
        left64_across(&w, &from);
        CHECK(w, u << one);
        w = u;
        left64_across(&w, &w);
        CHECK(w, u << one);
        from = u;
        w = 0;
        right64_across(&w, &from);
        CHECK(w, u >> one);
        w = u;
        right64_across(&w, &w);
        CHECK(w, u >> one);

        CHECK(right64_between(u, 0x0000000180008001ULL),
              ((u + 0x0000000180008001ULL) >> one) + 0x0000000180008001ULL);
        CHECK(left64_twice(u), u << (one + one));

        for (k = 0; k < 4; k++) {
            volatile int amount = amounts[k];
            CHECK(left64_bytes(u, k), u << amount);
            CHECK(right64_bytes(u, k), u >> amount);
            CHECK(signed64_bytes(s, k), s >> amount);
        }
    }

    /* Carries out of each word, and into each. */
    i = 0;
    CHECK(sum64(0x000000000000FFFFULL, 1), 0x0000000000010000ULL);
    CHECK(sum64(0x00000000FFFFFFFFULL, 1), 0x0000000100000000ULL);
    CHECK(sum64(0x0000FFFFFFFFFFFFULL, 1), 0x0001000000000000ULL);
    CHECK(sum64(0xFFFFFFFFFFFFFFFFULL, 1), 0x0000000000000000ULL);
    CHECK(sum64(0x0123456789ABCDEFULL, 0xFEDCBA9876543210ULL), 0xFFFFFFFFFFFFFFFFULL);
    CHECK(sum64(0x8000800080008000ULL, 0x8000800080008000ULL), 0x0001000100010000ULL);
    {
        uint64_t p = 0x00000000FFFF8000ULL, q = 0x0000000000008000ULL;
        sum64_in_place(&p, &q);
        CHECK(p, 0x0000000100000000ULL);
        sum64_in_place(&p, &p);
        CHECK(p, 0x0000000200000000ULL);
    }

    if (fails) {
        printf("%d failures\n", fails);
        return 1;
    }
    printf("success\n");
    return 0;
}
