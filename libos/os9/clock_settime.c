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
#include <time.h>

/* F$STime: set the time of day from a packet of year - 1900, month, day,
 * hour, minute and second. In the shared OS-9 call library beside
 * _os_getime, which <os9.h> declares; it does not declare this one. */
int _os_setime(const void *);

int
clock_settime(clockid_t clock_id, const struct timespec *tp)
{
    unsigned char t[6];
    long          days, second, era, year;
    unsigned long day_of_era, year_of_era, day_of_year, month;

    if (clock_id != CLOCK_REALTIME || tp->tv_sec < 0 || tp->tv_nsec < 0
        || tp->tv_nsec >= 1000000000L) {
        errno = EINVAL;
        return -1;
    }
    /* The year is one byte, counted from 1900: nothing from 2156 on. */
    if (tp->tv_sec >= (time_t)(2156 - 1970) * 366 * 86400L) {
        errno = EINVAL;
        return -1;
    }
    days = (long)(tp->tv_sec / 86400L);
    second = (long)(tp->tv_sec % 86400L);

    /* The date of a day counted from 1970-01-01: the inverse of
     * gettimeofday's days_from_date, with the year starting in March. */
    days += 719468L;
    era = days / 146097L;
    day_of_era = (unsigned long)(days - era * 146097L);
    year_of_era
        = (day_of_era - day_of_era / 1460 + day_of_era / 36524UL - day_of_era / 146096UL) / 365;
    day_of_year = day_of_era - (365 * year_of_era + year_of_era / 4 - year_of_era / 100);
    month = (5 * day_of_year + 2) / 153;
    year = (long)year_of_era + era * 400 + (month >= 10);
    if (year > 2155) {
        errno = EINVAL;
        return -1;
    }
    t[0] = (unsigned char)(year - 1900);
    t[1] = (unsigned char)(month < 10 ? month + 3 : month - 9);
    t[2] = (unsigned char)(day_of_year - (153 * month + 2) / 5 + 1);
    t[3] = (unsigned char)(second / 3600);
    t[4] = (unsigned char)(second / 60 % 60);
    t[5] = (unsigned char)(second % 60);
    return OS9_RESULT(_os_setime(t));
}
