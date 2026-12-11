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

/* The OS-9 layer's time functions against a running NitrOS-9: the one
 * clock is the time of day in whole seconds, it can be set, a wait is
 * measured against it, and there is no processor time. */

#define _GNU_SOURCE /* for CLOCK_MONOTONIC until it is visible for POSIX.1-2008 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/times.h>
#include <time.h>

#define check(condition, message)                      \
    do {                                               \
        if (!(condition)) {                            \
            printf("%s: %s\n", (message), #condition); \
            exit(1);                                   \
        }                                              \
    } while (0)

/* 2026-12-11 12:34:00 UTC, and the first second of 2156, which the
 * system's one-byte year cannot hold. */
#define A_TIME   1796992440L
#define TOO_LATE 5869584000LL

/* How late the clock may read. The least a wait lasts is checked to the
 * second, the most only loosely: how the system's seconds relate to the
 * program's progress is the emulator's business. (The time set is the
 * start of a minute for the same reason. Set four seconds short of one,
 * this test took three seconds longer to run under usim.) */
#define SLACK 10

int
main(void)
{
    struct timespec ts, now, start;
    struct tm      *tm;
    struct tms      tms;
    time_t          before;
    int             save_errno;

    /* No processor time: clock() says so as C asks it to. */
    errno = 0;
    check(times(&tms) == (clock_t)-1 && errno == ENOSYS, "times");
    check(clock() == (clock_t)-1, "clock");

    ts.tv_sec = 0;
    ts.tv_nsec = 5;
    check(clock_getres(CLOCK_REALTIME, &ts) == 0, "resolution");
    check(ts.tv_sec == 1 && ts.tv_nsec == 0, "one second");
    check(clock_getres(CLOCK_REALTIME, NULL) == 0, "resolution not wanted");
    errno = 0;
    check(clock_getres(CLOCK_MONOTONIC, &ts) == -1 && errno == EINVAL, "no other clock");
    errno = 0;
    check(clock_gettime(CLOCK_MONOTONIC, &now) == -1 && errno == EINVAL, "no other clock to read");

    /* Set, and read back. (The time found is put back at the end: other
     * tests may run after this one in the same boot.) */
    check(clock_gettime(CLOCK_REALTIME, &start) == 0, "the time found");
    ts.tv_sec = A_TIME;
    ts.tv_nsec = 0;
    check(clock_settime(CLOCK_REALTIME, &ts) == 0, "set");
    check(clock_gettime(CLOCK_REALTIME, &now) == 0, "read");
    check(now.tv_sec >= A_TIME && now.tv_sec <= A_TIME + SLACK && now.tv_nsec == 0,
          "read what was set");
    check(time(NULL) >= A_TIME && time(NULL) <= A_TIME + SLACK, "time agrees");
    tm = gmtime(&now.tv_sec);
    check(tm->tm_year == 126 && tm->tm_mon == 11 && tm->tm_mday == 11, "the date set");
    check(tm->tm_hour == 12 && tm->tm_min == 34, "the hour and minute set");

    /* What cannot be set. */
    errno = 0;
    ts.tv_sec = TOO_LATE;
    check(clock_settime(CLOCK_REALTIME, &ts) == -1 && errno == EINVAL, "a year past the byte");
    errno = 0;
    ts.tv_sec = -1;
    check(clock_settime(CLOCK_REALTIME, &ts) == -1 && errno == EINVAL, "before 1970");
    errno = 0;
    ts.tv_sec = A_TIME;
    ts.tv_nsec = 1000000000L;
    check(clock_settime(CLOCK_REALTIME, &ts) == -1 && errno == EINVAL, "bad nanoseconds");
    errno = 0;
    ts.tv_nsec = 0;
    check(clock_settime(CLOCK_MONOTONIC, &ts) == -1 && errno == EINVAL, "no other clock to set");
    check(time(NULL) >= A_TIME && time(NULL) <= A_TIME + 2 * SLACK, "time left alone");

    /* Errors from a wait come back as the return value, leaving errno
     * alone. */
    errno = 0;
    save_errno = errno;
    ts.tv_sec = 0;
    ts.tv_nsec = 1000000000L;
    check(clock_nanosleep(CLOCK_REALTIME, 0, &ts, NULL) == EINVAL, "bad time");
    ts.tv_nsec = 0;
    check(clock_nanosleep(CLOCK_MONOTONIC, 0, &ts, NULL) == EINVAL, "bad clock");
    check(errno == save_errno, "errno unchanged");
    check(clock_nanosleep(CLOCK_REALTIME, 0, &ts, NULL) == 0, "no wait at all");

    /* A wait lasts at least as long as was asked, and not much longer. */
    before = time(NULL);
    ts.tv_sec = 1;
    check(clock_nanosleep(CLOCK_REALTIME, 0, &ts, NULL) == 0, "a second");
    check(time(NULL) - before >= 1 && time(NULL) - before <= SLACK, "a second went by");
    before = time(NULL);
    ts.tv_sec = 0;
    ts.tv_nsec = 1;
    check(nanosleep(&ts, NULL) == 0, "a nanosecond");
    check(time(NULL) - before >= 1 && time(NULL) - before <= SLACK, "rounded up to the clock");

    /* An absolute time: already past, and one to come. */
    ts.tv_sec = time(NULL) - 5;
    ts.tv_nsec = 0;
    before = time(NULL);
    check(clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, &ts, NULL) == 0, "a time gone by");
    check(time(NULL) - before <= SLACK, "returned at once");
    ts.tv_sec = time(NULL) + 2;
    check(clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, &ts, NULL) == 0, "a time to come");
    check(time(NULL) >= ts.tv_sec && time(NULL) <= ts.tv_sec + SLACK, "the time came");

    check(clock_gettime(CLOCK_REALTIME, &now) == 0, "the time at the end");
    start.tv_sec += now.tv_sec - A_TIME;
    check(clock_settime(CLOCK_REALTIME, &start) == 0, "the time put back");

    printf("success\n");
    return 0;
}
