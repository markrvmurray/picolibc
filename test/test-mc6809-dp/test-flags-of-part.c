/*
 * A branch on one byte of a 16-bit value, straight after an instruction that
 * set the flags from all sixteen bits.
 *
 * The compiler drops a test of a register when the instruction before it has
 * already set the flags from that register. `mul` and a 16-bit load set them
 * from the whole of D: after `mul`, Z says whether the product is zero, not
 * whether its high byte or its low byte is. A `tsta` or `tstb` after one is
 * not redundant, and without it the branch is taken on the wrong value.
 *
 * Each function below branches on a part. The operands are chosen so that
 * the part is zero while the whole is not, and the other way about, and they
 * come from a volatile array so that nothing folds.
 */
#include <stdio.h>
#include <stdint.h>

static int calls;

static void __attribute__((noinline)) hit(void) { calls++; }

/* The high byte of an 8x8 product. */
static void __attribute__((noinline)) mul_high(uint8_t a, uint8_t b)
{
    unsigned r = a * b;
    if (r >> 8)
        hit();
}

/* Its low byte. */
static void __attribute__((noinline)) mul_low(uint8_t a, uint8_t b)
{
    if ((uint8_t)(a * b))
        hit();
}

/* The whole product, which mul's Z does describe. */
static void __attribute__((noinline)) mul_whole(uint8_t a, uint8_t b)
{
    unsigned r = a * b;
    if (r)
        hit();
}

/* One byte of a word that has just been loaded and stored. */
static unsigned sink;

static void __attribute__((noinline)) word_low(const unsigned *p)
{
    unsigned x = *p;
    sink = x;
    if ((uint8_t)x)
        hit();
}

static void __attribute__((noinline)) word_high(const unsigned *p)
{
    unsigned x = *p;
    sink = x;
    if (x & 0xff00)
        hit();
}

/* One byte of a sum. */
static void __attribute__((noinline)) sum_low(unsigned x, unsigned y)
{
    unsigned s = x + y;
    sink = s;
    if ((uint8_t)s)
        hit();
}

static int check(const char *what, int want)
{
    int got = calls;
    calls = 0;
    if (got == want)
        return 0;
    printf("FAIL %s: branch taken %d time(s), expected %d\n", what, got, want);
    return 1;
}

int main(void)
{
    static volatile uint8_t b[] = { 1, 16, 0, 255 };
    static volatile unsigned w[] = { 0x0100, 0x0001, 0x0000, 0x00ff, 0xff00 };
    int fails = 0;
    unsigned v;

    /* 1 * 1 = $0001: high byte zero, low byte and product not. */
    mul_high(b[0], b[0]);   fails += check("mul_high(1, 1)", 0);
    mul_low(b[0], b[0]);    fails += check("mul_low(1, 1)", 1);
    mul_whole(b[0], b[0]);  fails += check("mul_whole(1, 1)", 1);
    /* 16 * 16 = $0100: low byte zero, high byte and product not. */
    mul_high(b[1], b[1]);   fails += check("mul_high(16, 16)", 1);
    mul_low(b[1], b[1]);    fails += check("mul_low(16, 16)", 0);
    mul_whole(b[1], b[1]);  fails += check("mul_whole(16, 16)", 1);
    /* 0 * 255 = 0: nothing. */
    mul_high(b[2], b[3]);   fails += check("mul_high(0, 255)", 0);
    mul_low(b[2], b[3]);    fails += check("mul_low(0, 255)", 0);
    mul_whole(b[2], b[3]);  fails += check("mul_whole(0, 255)", 0);
    /* 255 * 255 = $fe01: everything. */
    mul_high(b[3], b[3]);   fails += check("mul_high(255, 255)", 1);
    mul_low(b[3], b[3]);    fails += check("mul_low(255, 255)", 1);

    v = w[0]; word_low(&v);   fails += check("word_low($0100)", 0);
    v = w[0]; word_high(&v);  fails += check("word_high($0100)", 1);
    v = w[1]; word_low(&v);   fails += check("word_low($0001)", 1);
    v = w[1]; word_high(&v);  fails += check("word_high($0001)", 0);
    v = w[2]; word_low(&v);   fails += check("word_low($0000)", 0);
    v = w[2]; word_high(&v);  fails += check("word_high($0000)", 0);

    /* $00ff + $0001 = $0100, $ff00 + $0100 = 0, $00ff + $ff00 = $ffff. */
    sum_low(w[3], w[1]);  fails += check("sum_low($00ff, $0001)", 0);
    sum_low(w[4], w[0]);  fails += check("sum_low($ff00, $0100)", 0);
    sum_low(w[3], w[4]);  fails += check("sum_low($00ff, $ff00)", 1);

    if (fails) {
        printf("%d check(s) failed\n", fails);
        return 1;
    }
    printf("flags of part: all correct\n");
    return 0;
}
