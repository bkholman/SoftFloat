<!-- Copyright 2026 Dezota LLC. SPDX-License-Identifier: MIT -->
# IBM: Retain subnormal information during narrowing conversions


These standalone C tests exercise the IBM specialization in SDL Hercules
SoftFloat. Each test uses the installed headers and static library from the
same build. The test sources are BSD-3-Clause. Retain the library's
`softfloat.LICENSE.txt` and existing notices if distributing a linked binary.

On Apple Silicon macOS use Xcode Command Line Tools and CMake 3.31.6.
Run these commands from the repository root on the test commit and again
on the correction, using a fresh build directory for each.

```sh
set -eu
export CC=/usr/bin/clang MACOSX_DEPLOYMENT_TARGET=14.0
test=LI-018
tests="$PWD/tests/li-018-binary-conversions"
build="$PWD/SoftFloat64.Release"
install="$PWD/softfloat-install"

cmake -S . -B "$build" \
    -DINSTALL_PREFIX="$install" -DLIB_INSTALL_DIR=lib/aarch64 \
    -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0
cmake --build "$build" --parallel 4
cmake --install "$build"

"$CC" -std=c11 -Wall -Wextra -Werror -arch arm64 -mmacosx-version-min=14.0 \
    -DLITTLEENDIAN -DSOFTFLOAT_FAST_INT64 -I"$install/include" \
    "$tests/$test.c" "$install/lib/aarch64/libSoftFloat64.a" -o "$build/$test"
"$build/$test"
```

The pristine executable reports mismatched result bits or flags and exits 1.
The executable linked against the corresponding fix exits 0.

LI-018 checks all three affected narrowing conversions. It exercises
  signed zero, exactly representable destination subnormals, unscaled
  source subnormals, and scaled underflow with precision rounding. The
  scale arguments are chosen to expose the saved normalized significand
  through the library API. Guest instructions choose their own scales.
