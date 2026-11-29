#!/usr/bin/env bash
# Makes carousel_art.c and carousel_art.h, the pictures of the set menu (the
# game carousel), from your own ROM sets (the sets are not part of this
# project, so neither are pictures of the games):
#
#   tools/carousel_frames.sh <romroot> <outdir>
#
# <romroot> holds the folders ZEROWING, HELLFIRE, OUTZONE and TRUXTON as on
# the SD card. The host harness runs each game to its title screen, the frame
# tools/carousel.txt names, into <outdir>/<game>/; then
# pico_shared/tools/mkcarousel.py scales them to the carousel's pictures.
set -euo pipefail
cd "$(dirname "$0")/.."

[ $# -eq 2 ] || { sed -n 2,11p "$0"; exit 1; }
roms=$1
out=$2

[ -x hosttest/tp_host ] || hosttest/build.sh

# shot <game> <frame> <view>: that frame into $out/<game>; --view: 0 the
# raster as it is, 2 upright
shot() {
    mkdir -p "$out/$1"
    ./hosttest/tp_host "$roms" "$1" "$(($2 + 1))" "$2" "$out/$1" --view "$3" > /dev/null 2>&1
    echo "$1 frame $2"
}
shot zerowing 660 0
shot hellfire 600 0
shot outzone 1350 2 # its title comes after frame 1000
shot truxton 540 2

python3 pico_shared/tools/mkcarousel.py tools/carousel.txt "$out" .
