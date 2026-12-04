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

/* Days from 1970-01-01 to a date in the Gregorian calendar (the usual
 * days-from-civil arithmetic, with March as the first month so that the
 * leap day comes last). */
static long
days_from_date(int year, unsigned month, unsigned day)
{
    long          era;
    unsigned      year_of_era, day_of_year;
    unsigned long day_of_era;

    year -= month <= 2;
    era = (year >= 0 ? year : year - 399) / 400;
    year_of_era = (unsigned)(year - era * 400);
    day_of_year = (153 * (month > 2 ? month - 3 : month + 9) + 2) / 5 + day - 1;
    day_of_era = year_of_era * 365UL + year_of_era / 4 - year_of_era / 100 + day_of_year;
    return era * 146097L + (long)day_of_era - 719468L;
}

/* F$Time: year-1900, month, day, hour, minute, second, from the Clock
 * module; the kernel keeps no zone, so the packet is read as UTC.  No
 * sub-second resolution on Level 1 (F$XTime would give it on Level 2).
 *
 * The seconds are worked out here and not by mktime.  mktime would apply
 * TZ to a time that has no zone, and it takes the library's lock: mkstemp
 * and its kin call this function to seed their names while they hold that
 * lock, and must not find it taken again. */
int
gettimeofday(struct timeval *__restrict tv, void *__restrict tz)
{
    unsigned char t[6];
    (void)tz;
    if (OS9_RESULT(_os_time(t)) != 0)
        return -1;
    tv->tv_sec = (time_t)days_from_date(1900 + t[0], t[1], t[2]) * 86400L
                 + t[3] * 3600L + t[4] * 60L + t[5];
    tv->tv_usec = 0;
    return 0;
}
