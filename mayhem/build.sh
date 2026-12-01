#!/usr/bin/env bash
# mayhem/build.sh — fallout2-ce: compile every engine source (except src/win32.cc, which holds
# main()) into a sanitized static lib, link the libFuzzer harnesses in mayhem/harnesses/ against
# it (+ -standalone reproducers), and build the functional oracle (mayhem/selftest.cc) against a
# second, normal-flags copy of the lib. Re-runnable and offline: SDL2/zlib come from apt,
# fpattern from /opt/toolchains/deps/fpattern-1.9 (baked by the Dockerfile).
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
FP=/opt/toolchains/deps/fpattern-1.9
SDL_CFLAGS="$(pkg-config --cflags sdl2)"
SDL_LIBS="$(pkg-config --libs sdl2)"
INC="-I$SRC/src -I$FP/include $SDL_CFLAGS"
LIBS="$FP/lib/libfpattern.a $SDL_LIBS -lz -lpthread -lm"
# build/ is gitignored by upstream (/build), so git clean -ffdX removes it.
B="$SRC/build/mayhem"
SOURCES=$(ls src/*.cc | grep -v '^src/win32.cc$')

# build_lib <outdir> <flags...> : compile every engine TU into <outdir>/libfallout.a
build_lib() {
  local out="$1"; shift
  mkdir -p "$out/obj"
  printf '%s\n' $SOURCES | xargs -P "$MAYHEM_JOBS" -I{} sh -c \
    '"$0" -std=c++17 '"$*"' '"$INC"' -c "$1" -o "$2/obj/$(basename "$1" .cc).o"' "$CXX" {} "$out"
  rm -f "$out/libfallout.a"
  ar rcs "$out/libfallout.a" "$out"/obj/*.o
}

# 1) Sanitized engine library (the fuzzed code is instrumented).
# UBSan `alignment` is relaxed (only that check): the engine reads packed on-disk structures through
# casts at arbitrary offsets (e.g. art.cc walks ArtFrame headers at odd offsets in every FRM whose
# frame size is odd), which is benign on x86 and would make every real FRM "crash". So is
# `nonnull-attribute`: sound_effects_list.cc passes the (NULL) entry array of an empty list to
# bsearch() with a count of 0, which every empty SNDLIST.LST reaches.
FUZZ_FLAGS="-O1 $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link"
LIB_FLAGS="$FUZZ_FLAGS"
case "$SANITIZER_FLAGS" in *undefined*) LIB_FLAGS="$LIB_FLAGS -fno-sanitize=alignment,nonnull-attribute" ;; esac
build_lib "$B/fuzz" $LIB_FLAGS

# 2) Harnesses: libFuzzer binary + standalone reproducer each.
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$B/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/standalone_main.o"
$CXX -std=c++17 $FUZZ_FLAGS $INC -c mayhem/harnesses/support.cc -o "$B/support.o"
for h in mayhem/harnesses/fuzz_*.cc; do
  name=$(basename "$h" .cc)
  $CXX -std=c++17 $FUZZ_FLAGS $INC -c "$h" -o "$B/$name.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$B/$name.o" "$B/support.o" "$B/lsan_off.o" \
      "$B/fuzz/libfallout.a" $LIBS -o "$SRC/$name"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$B/$name.o" "$B/support.o" "$B/lsan_off.o" "$B/standalone_main.o" \
      "$B/fuzz/libfallout.a" $LIBS -o "$SRC/$name-standalone"
done

# 3) Functional oracle: normal flags, independent build of the same engine sources.
build_lib "$B/test" -O1 $COVERAGE_FLAGS
$CXX -std=c++17 -O1 $COVERAGE_FLAGS $INC mayhem/selftest.cc mayhem/harnesses/support.cc "$B/test/libfallout.a" $LIBS \
    -o "$B/selftest"
echo "build.sh: done"
