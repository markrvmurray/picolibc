/*
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Copyright © 2026 Mark Murray
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials provided
 *    with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
 * OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "os9-private.h"
#include <sys/time.h>
#include <time.h>

/* Wait until the time of day reaches a second, giving up the processor
 * meanwhile. OS-9 sleeps by the clock tick and has no call that says how
 * many ticks make a second, which varies with the machine, so the wait is
 * measured against the one clock there is: F$Time, in whole seconds. A
 * relative wait therefore ends on the first second boundary at or after
 * the time asked for plus one, never early and up to a second late, which
 * is the resolution clock_getres reports.
 *
 * Returns an error number, not -1: that is clock_nanosleep's convention. */
int
clock_nanosleep(clockid_t clock_id, int flags, const struct timespec *rqtp, struct timespec *rmtp)
{
    struct timeval now;
    time_t         until;

    (void)rmtp; /* written only when a signal cuts the wait short */
    if (clock_id != CLOCK_REALTIME || rqtp->tv_nsec < 0 || rqtp->tv_nsec >= 1000000000L)
        return EINVAL;
    until = rqtp->tv_sec + (rqtp->tv_nsec != 0);
    if (!(flags & TIMER_ABSTIME)) {
        if (rqtp->tv_sec < 0)
            return EINVAL;
        if (until == 0)
            return 0;
        if (gettimeofday(&now, NULL) != 0)
            return errno;
        /* The clock's reading is the second now under way: one more
         * sees the whole of the time asked for go by. */
        until += now.tv_sec + 1;
    }
    for (;;) {
        if (gettimeofday(&now, NULL) != 0)
            return errno;
        if (now.tv_sec >= until)
            return 0;
        /* One tick: the rest of this time slice. */
        (void)_os_sleep(1);
    }
}
