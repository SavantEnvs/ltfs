#!/usr/bin/env bash
#
# mayhem/build.sh — build libltfs twice (sanitized for the fuzz harnesses, normal flags for the
# known-answer self-test), then the harnesses and the self-test. Re-runnable and offline: autotools is
# regenerated every run, build trees live in the gitignored /build/, apt -dev packages and uthash come
# from the image (mayhem/Dockerfile).
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
UTHASH_INC=/opt/toolchains/deps/uthash-2031adf/include
INCS="-I/usr/include/libxml2 -I/usr/include/uuid -I/usr/include/fuse -D_FILE_OFFSET_BITS=64 -D_GNU_SOURCE"
LIBS="-lxml2 -licui18n -licuuc -licudata -luuid -lfuse -lpthread -lrt -ldl -lm"

./autogen.sh >/dev/null

# build_libltfs <dir> <cflags>: out-of-tree static libltfs (+ its message bundles) in <dir>
build_libltfs() {
  local dir="$1" cflags="$2"
  mkdir -p "$dir"
  ( cd "$dir"
    "$SRC/configure" --disable-snmp --enable-static --disable-shared CC="$CC" \
        CFLAGS="$cflags -I$UTHASH_INC" >/dev/null
    # the message-bundle rules run ./make_message_src.sh and read the bundle sources from the cwd,
    # so an out-of-tree build needs them next to the generated Makefile (-n: keep that Makefile)
    cp -rn "$SRC/messages/." messages/
    make -j"$MAYHEM_JOBS" -C messages >/dev/null
    make -j"$MAYHEM_JOBS" -C src/libltfs >/dev/null )
}

# 1) Known-answer self-test with the project's NORMAL flags (the test.sh oracle).
build_libltfs build/test "-g -O2 $COVERAGE_FLAGS"
$CC -g -O2 $COVERAGE_FLAGS -I"$SRC/src" -I"$SRC/build/test" -I"$UTHASH_INC" $INCS \
    mayhem/selftest.c build/test/src/libltfs/.libs/libltfs.a $LIBS $COVERAGE_FLAGS \
    -o /mayhem/ltfs_selftest

# 2) Sanitized libltfs, so the fuzzed code is instrumented.
build_libltfs build/san "$SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.c -o build/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build/standalone_main.o

for h in fuzz_xml_index fuzz_xml_label fuzz_index_criteria fuzz_config_file fuzz_pathname; do
  common=(-I"$SRC/src" -I"$SRC/build/san" -I"$UTHASH_INC" $INCS mayhem/harnesses/$h.c
          build/lsan_off.o build/san/src/libltfs/.libs/libltfs.a $LIBS)
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "${common[@]}" -o /mayhem/$h
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS build/standalone_main.o "${common[@]}" -o /mayhem/$h-standalone
done
