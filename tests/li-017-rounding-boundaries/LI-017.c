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
    const unsigned inexact = softfloat_flag_inexact;
    const unsigned incremented = softfloat_flag_incremented;
    const unsigned overflow = softfloat_flag_overflow;

    static const struct {
        const char *name;
        unsigned mode;
        bool negative, infinity;
    } overflow_cases[] = {
        { "nearest even positive", softfloat_round_near_even, false, true },
        { "nearest even negative", softfloat_round_near_even, true, true },
        { "nearest away positive", softfloat_round_near_maxMag, false, true },
        { "toward zero positive", softfloat_round_minMag, false, false },
        { "toward zero negative", softfloat_round_minMag, true, false },
        { "toward +infinity positive", softfloat_round_max, false, true },
        { "toward +infinity negative", softfloat_round_max, true, false },
        { "toward -infinity positive", softfloat_round_min, false, false },
        { "toward -infinity negative", softfloat_round_min, true, true },
        { "sticky positive", softfloat_round_stickybit, false, false },
    };

    /* Doubling the largest finite value overflows with exact significand. */
    for (size_t i = 0; i < sizeof overflow_cases / sizeof overflow_cases[0]; ++i) {
        char label[100];
        uint32_t sign32 = overflow_cases[i].negative ? UINT32_C(0x80000000) : 0;
        uint64_t sign64 = overflow_cases[i].negative ? UINT64_C(0x8000000000000000) : 0;
        float32_t input32 = { sign32 | UINT32_C(0x7f7fffff) };
        float64_t input64 = { sign64 | UINT64_C(0x7fefffffffffffff) };
        unsigned flags = overflow | inexact;
        if (overflow_cases[i].infinity)
            flags |= incremented;

        softfloat_roundingMode = overflow_cases[i].mode;
        snprintf(label, sizeof label, "f32_add: %s", overflow_cases[i].name);
        softfloat_exceptionFlags = 0;
        float32_t result32 = f32_add(input32, input32);
        check(label, result32.v, input32.v + overflow_cases[i].infinity,
              softfloat_exceptionFlags, flags);

        snprintf(label, sizeof label, "f32_scaledResult: %s", overflow_cases[i].name);
        result32 = f32_scaledResult(-192);
        check(label, result32.v, sign32 | UINT32_C(0x1fffffff),
              softfloat_exceptionFlags, overflow);

        snprintf(label, sizeof label, "f64_add: %s", overflow_cases[i].name);
        softfloat_exceptionFlags = 0;
        float64_t result64 = f64_add(input64, input64);
        check(label, result64.v, input64.v + overflow_cases[i].infinity,
              softfloat_exceptionFlags, flags);

        snprintf(label, sizeof label, "f64_scaledResult: %s", overflow_cases[i].name);
        result64 = f64_scaledResult(-1536);
        check(label, result64.v, sign64 | UINT64_C(0x1fffffffffffffff),
              softfloat_exceptionFlags, overflow);
    }

    static const struct {
        const char *name;
        uint64_t bits;
        unsigned mode;
        int64_t result;
        bool inexact, incremented;
    } integer_cases[] = {
        { "exact 2", UINT64_C(0x4000000000000000),
          softfloat_round_near_even, 2, false, false },
        { "2.25 below half", UINT64_C(0x4002000000000000),
          softfloat_round_near_even, 2, true, false },
        { "2.5 ties to 2", UINT64_C(0x4004000000000000),
          softfloat_round_near_even, 2, true, false },
        { "3.5 ties to 4", UINT64_C(0x400c000000000000),
          softfloat_round_near_even, 4, true, true },
        { "-2.25 rounds away", UINT64_C(0xc002000000000000),
          softfloat_round_min, -3, true, true },
        { "sticky 2.25 increases magnitude", UINT64_C(0x4002000000000000),
          softfloat_round_stickybit, 3, true, true },
        { "sticky -2.25 increases magnitude", UINT64_C(0xc002000000000000),
          softfloat_round_stickybit, -3, true, true },
        { "sticky 3.25 retains magnitude", UINT64_C(0x400a000000000000),
          softfloat_round_stickybit, 3, true, false },
    };

    for (size_t i = 0; i < sizeof integer_cases / sizeof integer_cases[0]; ++i) {
        char label[100];
        float64_t input = { integer_cases[i].bits };
        unsigned flags = (integer_cases[i].inexact ? inexact : 0) |
                         (integer_cases[i].incremented ? incremented : 0);

        snprintf(label, sizeof label, "f64_to_i32: %s", integer_cases[i].name);
        softfloat_exceptionFlags = 0;
        int_fast32_t result32 = f64_to_i32(input, integer_cases[i].mode, true);
        check(label, result32, integer_cases[i].result, softfloat_exceptionFlags, flags);

        snprintf(label, sizeof label, "f64_to_i64: %s", integer_cases[i].name);
        softfloat_exceptionFlags = 0;
        int_fast64_t result64 = f64_to_i64(input, integer_cases[i].mode, true);
        check(label, result64, integer_cases[i].result, softfloat_exceptionFlags, flags);
    }

    /* The rounded signed result is out of range even though it fits unsigned. */
    softfloat_exceptionFlags = 0;
    int_fast32_t invalid32 = f64_to_i32((float64_t){UINT64_C(0x41dfffffffe00000)},
                                        softfloat_round_near_even, true);
    check("f64_to_i32: 2^31 - 0.5", invalid32, INT32_MAX,
          softfloat_exceptionFlags, softfloat_flag_invalid);

    /* Binary128 can represent the halfway value at the i64 boundary exactly. */
    softfloat_exceptionFlags = 0;
    float128_t boundary64 = { { UINT64_C(0xfffe000000000000),
                                 UINT64_C(0x403dffffffffffff) } };
    int_fast64_t invalid64 = f128_to_i64(boundary64, softfloat_round_near_even, true);
    check("f128_to_i64: 2^63 - 0.5", invalid64, INT64_MAX,
          softfloat_exceptionFlags, softfloat_flag_invalid);

    return failures != 0;
}
