/*
 * SPDX-License-Identifier: BSD-3-Clause
 * Copyright 2026 Dezota LLC
 */

#include <inttypes.h>
#include <stdio.h>

#include "softfloat.h"

#ifndef IBM_IEEE
#error This regression requires the SoftFloat IBM_IEEE specialization.
#endif

static unsigned failures;

static void check(const char *label, uint64_t actual, uint64_t expected,
                  unsigned flags, unsigned expected_flags)
{
    if (actual == expected && flags == expected_flags)
        return;
    fprintf(stderr, "%s: result=%016" PRIx64 ", flags=%02x;"
                    " expected=%016" PRIx64 ", flags=%02x\n",
            label, actual, flags, expected, expected_flags);
    ++failures;
}

int main(void)
{
    /* Encode the same NaN classes and payloads in both precisions. */
    static const uint32_t bits32[] = {
        0x3f800000, 0x7f800001, 0xff800002, 0x7f800003,
        0x7fc00001, 0xffc00002, 0x7fc00003,
    };
    static const uint64_t bits64[] = {
        UINT64_C(0x3ff0000000000000),
        UINT64_C(0x7ff0000000000001), UINT64_C(0xfff0000000000002),
        UINT64_C(0x7ff0000000000003), UINT64_C(0x7ff8000000000001),
        UINT64_C(0xfff8000000000002), UINT64_C(0x7ff8000000000003),
    };
    enum { one, s1, s2, s3, q1, q2, q3 };
    static const struct {
        const char *name;
        unsigned a, b, c, result, flags;
    } cases[] = {
        { "signaling A and C", s1, one, s3, q1, softfloat_flag_invalid },
        { "signaling B and C", one, s2, s3, q2, softfloat_flag_invalid },
        { "three signaling NaNs", s1, s2, s3, q1, softfloat_flag_invalid },
        { "signaling B with quiet A", q1, s2, q3, q2, softfloat_flag_invalid },
        { "signaling C with quiet product", q1, one, s3, q3, softfloat_flag_invalid },
        { "signaling C with finite product", one, one, s3, q3, softfloat_flag_invalid },
        { "two quiet factors and quiet C", q1, q2, q3, q1, 0 },
        { "quiet B and C", one, q2, q3, q2, 0 },
        { "quiet C with finite product", one, one, q3, q3, 0 },
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        unsigned a = cases[i].a, b = cases[i].b, c = cases[i].c;
        char label[100];

        snprintf(label, sizeof label, "f32_mulAdd: %s", cases[i].name);
        softfloat_exceptionFlags = 0;
        float32_t result32 = f32_mulAdd((float32_t){bits32[a]},
                                        (float32_t){bits32[b]},
                                        (float32_t){bits32[c]});
        check(label, result32.v, bits32[cases[i].result],
              softfloat_exceptionFlags, cases[i].flags);

        snprintf(label, sizeof label, "f64_mulAdd: %s", cases[i].name);
        softfloat_exceptionFlags = 0;
        float64_t result64 = f64_mulAdd((float64_t){bits64[a]},
                                        (float64_t){bits64[b]},
                                        (float64_t){bits64[c]});
        check(label, result64.v, bits64[cases[i].result],
              softfloat_exceptionFlags, cases[i].flags);
    }
    return failures != 0;
}
