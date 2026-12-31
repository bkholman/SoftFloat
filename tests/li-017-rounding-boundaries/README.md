<!-- Copyright 2026 Dezota LLC. SPDX-License-Identifier: MIT -->
# IBM: Correct scaling and integer rounding at range boundaries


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
test=LI-017
tests="$PWD/tests/li-017-rounding-boundaries"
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

LI-017 checks binary32 and binary64 overflow with and without scaling,
  followed by signed i32/i64 conversion flags at exact, halfway, sticky-bit,
  and signed-range boundaries. Sticky-bit rounding here is the IBM mode.
