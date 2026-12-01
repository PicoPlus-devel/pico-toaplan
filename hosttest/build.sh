#!/usr/bin/env bash
# Build the host harnesses:
#   hosttest/tp_host    - the Toaplan core (CPUs, sound, video, ROM loader)
#
# The core in toaplan/ has no Pico dependencies; this compiles it for Linux
# with ASan. Drop -fsanitize=address (and use -O2) for timing measurements:
#   OPT="-O2" hosttest/build.sh
# With SDL2 installed (libsdl2-dev), tp_host also gets live mode (--live,
# hosttest/host_sdl.c): a window, sound and the keyboard.
set -euo pipefail
cd "$(dirname "$0")/.."

SDL=()
if pkg-config --exists sdl2 2>/dev/null; then
  SDL=(-DHOST_SDL=1 $(pkg-config --cflags sdl2))
  SDL_LIBS=$(pkg-config --libs sdl2)
  echo "SDL2 $(pkg-config --modversion sdl2) found: tp_host with live mode (--live)"
else
  SDL_LIBS=
  echo "SDL2 not found: tp_host without live mode (install libsdl2-dev for --live)"
fi

OPT=${OPT:--O1 -g -fsanitize=address -fno-omit-frame-pointer}
# emu8950 (the YM3812) as CMakeLists.txt builds it: the per-sample path, which
# has the rhythm mode (Zero Wing uses it); the linear one does not
EMU8950=(
  -DUSE_EMU8950_OPL=1 -DEMU8950_NO_RATECONV=1 -DEMU8950_NO_TLL=1 -DEMU8950_NO_WAVE_TABLE_MAP=1
  -DEMU8950_NO_FLOAT=1 -DEMU8950_NO_TIMER=1 -DEMU8950_NO_TEST_FLAG=1 -DEMU8950_SIMPLER_NOISE=1
  -DEMU8950_SHORT_NOISE_UPDATE_CHECK=1 -DEMU8950_LINEAR_SKIP=1 -DEMU8950_LINEAR_END_OF_NOTE_OPTIMIZATION=1
  -DEMU8950_NO_PERCUSSION_MODE=0 -DEMU8950_LINEAR=0 -DEMU8950_SLOT_RENDER=0
  -fms-extensions
)
COMMON=(
  $OPT -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare
  -D_DEFAULT_SOURCE -DTP_M68K_PROFILE=1 ${DEFS:-} "${EMU8950[@]}"
  -I toaplan -I toaplan/musashi -I toaplan/emu8950 -I third_party/miniz -I pico_shared
  -DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_ARCHIVE_APIS -DMINIZ_NO_DEFLATE_APIS
  -DMINIZ_NO_ZLIB_APIS -DMINIZ_NO_ZLIB_COMPATIBLE_NAMES
)
CFLAGS=("${COMMON[@]}" -std=c11)
CXXFLAGS=("${COMMON[@]}" -std=c++17)

C_SRC=(
  toaplan/tp.c
  toaplan/tp_sndcpu.c
  toaplan/tp_sets.c
  toaplan/tp_load.c
  toaplan/tp_video.c
  toaplan/tp_sound.c
  toaplan/tp_input.c
  toaplan/romload.c
  toaplan/tp_flash.c
  pico_shared/flashstore_core.c
  toaplan/cpu/z80.c
  toaplan/musashi/m68kcpu.c
  toaplan/musashi/m68kops.c
  toaplan/emu8950/emu8950.c
  third_party/miniz/miniz.c
)
CXX_SRC=(
  toaplan/emu8950/slot_render.cpp
)

mkdir -p hosttest/obj
OBJS=()
for f in "${C_SRC[@]}"; do
  o="hosttest/obj/$(basename "$f" .c).o"
  gcc "${CFLAGS[@]}" -c "$f" -o "$o"
  OBJS+=("$o")
done
for f in "${CXX_SRC[@]}"; do
  o="hosttest/obj/$(basename "$f" .cpp).o"
  g++ "${CXXFLAGS[@]}" -c "$f" -o "$o"
  OBJS+=("$o")
done
gcc "${CFLAGS[@]}" "${SDL[@]}" -c hosttest/tp_host.c -o hosttest/obj/tp_host.o
HOSTOBJ=(hosttest/obj/tp_host.o)
if [ ${#SDL[@]} -gt 0 ]; then
  gcc "${CFLAGS[@]}" "${SDL[@]}" -c hosttest/host_sdl.c -o hosttest/obj/host_sdl.o
  HOSTOBJ+=(hosttest/obj/host_sdl.o)
fi
g++ "${COMMON[@]}" "${HOSTOBJ[@]}" "${OBJS[@]}" $SDL_LIBS -lm -o hosttest/tp_host
echo "built hosttest/tp_host"
