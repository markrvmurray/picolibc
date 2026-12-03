/*
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * A direct-page array reached at an index known only at run time and at
 * constant indexes, in the same function.
 *
 * The run-time index keeps the array whole (the optimiser would otherwise
 * split it into separate variables), so the constant-index accesses are
 * accesses to an element at an offset. The compiler once folded such a load
 * into the arithmetic that used it with the element's one-byte direct-page
 * address standing as an index register, and, having no way to copy a byte
 * into one, emitted a placeholder that assembled as SWI3: the program
 * trapped where the copy should have been.
 */
#include <stdio.h>
#include <stdint.h>

static __directpage uint8_t  da[4];
static __directpage uint16_t dw[2];

__attribute__((noinline)) static void
put(uint8_t i, uint8_t y)
{
    da[i & 3] = y;
    da[3] = (uint8_t)(da[2] + y);
}

__attribute__((noinline)) static uint8_t
get(uint8_t i)
{
    return da[i & 3];
}

__attribute__((noinline)) static void
putw(uint8_t i, uint16_t y)
{
    dw[i & 1] = y;
    dw[1] = (uint16_t)(dw[0] + y);
}

__attribute__((noinline)) static uint16_t
getw(uint8_t i)
{
    return dw[i & 1];
}

int
main(void)
{
    put(2, 5);                  /* da[2] = 5, da[3] = 5 + 5 */
    if (get(2) != 5 || get(3) != 10) {
        printf("FAIL bytes 1: %u %u\n", (unsigned)get(2), (unsigned)get(3));
        return 1;
    }
    put(0, 7);                  /* da[0] = 7, da[3] = 5 + 7 */
    if (get(0) != 7 || get(1) != 0 || get(2) != 5 || get(3) != 12) {
        printf("FAIL bytes 2: %u %u %u %u\n", (unsigned)get(0), (unsigned)get(1), (unsigned)get(2), (unsigned)get(3));
        return 1;
    }
    putw(0, 1000);              /* dw[0] = 1000, dw[1] = 1000 + 1000 */
    if (getw(0) != 1000 || getw(1) != 2000) {
        printf("FAIL words 1: %u %u\n", (unsigned)getw(0), (unsigned)getw(1));
        return 1;
    }
    putw(1, 3);                 /* dw[1] = 3, then dw[1] = 1000 + 3 */
    if (getw(0) != 1000 || getw(1) != 1003) {
        printf("FAIL words 2: %u %u\n", (unsigned)getw(0), (unsigned)getw(1));
        return 1;
    }
    printf("PASS\n");
    return 0;
}
