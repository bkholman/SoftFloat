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
    const unsigned tiny = softfloat_flag_tiny;
    const unsigned underflow = tiny | softfloat_flag_underflow;
    const unsigned inexact = softfloat_flag_inexact;
    const unsigned incremented = softfloat_flag_incremented;

    /* Choose a library scale for each source so its normalized exponent is
       zero after scaling. The largest source fraction below is 1.5 x 2^-16383. */
    static const struct {
        const char *name;
        uint64_t high, low;
        int scale;
        bool negative;
        uint32_t scaled32;
        uint64_t scaled64;
    } binary128_cases[] = {
        { "high significand subnormal", UINT64_C(0x0000c00000000000), 0, 16383,
          false, UINT32_C(0x3fc00000), UINT64_C(0x3ff8000000000000) },
        { "smallest negative subnormal", UINT64_C(0x8000000000000000), 1, 16494,
          true, UINT32_C(0xbf800000), UINT64_C(0xbff0000000000000) },
    };

    softfloat_roundingMode = softfloat_round_near_even;
    softfloat_detectTininess = softfloat_tininess_afterRounding;
    for (size_t i = 0; i < sizeof binary128_cases / sizeof binary128_cases[0]; ++i) {
        char label[100];
        float128_t input = { { binary128_cases[i].low, binary128_cases[i].high } };

        snprintf(label, sizeof label, "f128_to_f32: %s", binary128_cases[i].name);
        softfloat_exceptionFlags = 0;
        float32_t result32 = f128_to_f32(input);
        uint32_t zero32 = binary128_cases[i].negative ? UINT32_C(0x80000000) : 0;
        check(label, result32.v, zero32, softfloat_exceptionFlags, underflow | inexact);

        snprintf(label, sizeof label, "scaled f128_to_f32: %s", binary128_cases[i].name);
        result32 = f32_scaledResult(binary128_cases[i].scale);
        check(label, result32.v, binary128_cases[i].scaled32,
              softfloat_exceptionFlags, underflow);

        snprintf(label, sizeof label, "f128_to_f64: %s", binary128_cases[i].name);
        softfloat_exceptionFlags = 0;
        float64_t result64 = f128_to_f64(input);
        uint64_t zero64 = binary128_cases[i].negative ? UINT64_C(0x8000000000000000) : 0;
        check(label, result64.v, zero64, softfloat_exceptionFlags, underflow | inexact);

        snprintf(label, sizeof label, "scaled f128_to_f64: %s", binary128_cases[i].name);
        result64 = f64_scaledResult(binary128_cases[i].scale);
        check(label, result64.v, binary128_cases[i].scaled64,
              softfloat_exceptionFlags, underflow);
    }

    /* 1.5 x 2^-1023 is binary64 subnormal and normalizes to 1.5. */
    softfloat_exceptionFlags = 0;
    float32_t result32 = f64_to_f32((float64_t){UINT64_C(0x000c000000000000)});
    check("f64_to_f32: positive source subnormal", result32.v, 0,
          softfloat_exceptionFlags, underflow | inexact);
    result32 = f32_scaledResult(1023);
    check("scaled f64_to_f32: positive source subnormal", result32.v, UINT32_C(0x3fc00000),
          softfloat_exceptionFlags, underflow);

    /* A low-word bit beyond destination precision must affect upward rounding. */
    float128_t sticky128 = { { 1, UINT64_C(0x0000800000000000) } };
    softfloat_roundingMode = softfloat_round_max;
    softfloat_exceptionFlags = 0;
    result32 = f128_to_f32(sticky128);
    check("f128_to_f32: upward underflow", result32.v, 1,
          softfloat_exceptionFlags, underflow | inexact | incremented);
    result32 = f32_scaledResult(16383);
    check("scaled f128_to_f32: low-word sticky bit", result32.v, UINT32_C(0x3f800001),
          softfloat_exceptionFlags, underflow | inexact | incremented);

    softfloat_exceptionFlags = 0;
    float64_t result64 = f128_to_f64(sticky128);
    check("f128_to_f64: upward underflow", result64.v, 1,
          softfloat_exceptionFlags, underflow | inexact | incremented);
    result64 = f64_scaledResult(16383);
    check("scaled f128_to_f64: low-word sticky bit", result64.v, UINT64_C(0x3ff0000000000001),
          softfloat_exceptionFlags, underflow | inexact | incremented);

    softfloat_roundingMode = softfloat_round_near_even;
    softfloat_exceptionFlags = 0;
    float128_t negative_zero = { { 0, UINT64_C(0x8000000000000000) } };
    result32 = f128_to_f32(negative_zero);
    check("f128_to_f32: negative zero", result32.v, UINT32_C(0x80000000),
          softfloat_exceptionFlags, 0);
    result64 = f128_to_f64(negative_zero);
    check("f128_to_f64: negative zero", result64.v, UINT64_C(0x8000000000000000),
          softfloat_exceptionFlags, 0);
    result32 = f64_to_f32((float64_t){UINT64_C(0x8000000000000000)});
    check("f64_to_f32: negative zero", result32.v, UINT32_C(0x80000000),
          softfloat_exceptionFlags, 0);

    /* 2^-149 and 2^-1074 are exactly representable in the destination. */
    softfloat_exceptionFlags = 0;
    result32 = f128_to_f32((float128_t){ { 0, UINT64_C(0x3f6a000000000000) } });
    check("f128_to_f32: exact destination subnormal", result32.v, 1,
          softfloat_exceptionFlags, tiny);
    softfloat_exceptionFlags = 0;
    result64 = f128_to_f64((float128_t){ { 0, UINT64_C(0x3bcd000000000000) } });
    check("f128_to_f64: exact destination subnormal", result64.v, 1,
          softfloat_exceptionFlags, tiny);
    softfloat_exceptionFlags = 0;
    result32 = f64_to_f32((float64_t){UINT64_C(0x36a0000000000000)});
    check("f64_to_f32: exact destination subnormal", result32.v, 1,
          softfloat_exceptionFlags, tiny);

    return failures != 0;
}
