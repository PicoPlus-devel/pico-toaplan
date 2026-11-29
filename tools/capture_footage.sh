#!/usr/bin/env bash
# Takes the pictures tools/mkartwork.py lays out from your own ROM sets (the
# sets are not part of this project, so neither are pictures of the games):
#
#   tools/capture_footage.sh <romroot> <outdir>
#
# <romroot> holds the folders ZEROWING, HELLFIRE, OUTZONE and TRUXTON as on
# the SD card. The host harness plays the attract mode, then each game with
# the input of tools/screenshots.sh; each picture is the game's picture
# alone, as PPM: Zero Wing's and Hellfire's 320x240 raster, Out Zone and
# Truxton upright (240x320). For every game there are two: title-<game>.ppm,
# its title screen, and play-<game>.ppm, a moment of play. The frames are
# those of tools/screenshots.sh, chosen with zerowing (2P set), hellfire (2P
# set), outzone and truxton; another version may show something else at the
# same frame. To change a part of the artwork, copy another frame over its
# name.
#
# From pico-bublbobl's tools/capture_footage.sh.
set -euo pipefail
cd "$(dirname "$0")/.."

[ $# -eq 2 ] || { sed -n 2,16p "$0"; exit 1; }
roms=$1
out=$2
work="$out/frames"

[ -x hosttest/tp_host ] || hosttest/build.sh

# run <dir> <game> <frames> <every> <view> [harness options]
run() {
    local dir=$1 game=$2 frames=$3 every=$4 view=$5
    shift 5
    mkdir -p "$work/$dir"
    ./hosttest/tp_host "$roms" "$game" "$frames" "$every" "$work/$dir" --view "$view" "$@" > /dev/null 2>&1
}
play=(--coin 1000 --start 1100 --play 1200)
# --view: 0 the raster as it is, 2 upright
run zerowing zerowing 2401 60 0 "${play[@]}"
run hellfire hellfire 1651 150 0 "${play[@]}"
run outzone outzone 1501 150 2 "${play[@]}"
run outzone-title outzone 1351 150 2 # its title comes after frame 1000
run truxton truxton 1501 60 2 "${play[@]}"

grab() { cp "$work/$1/view_$(printf %05d "$2").ppm" "$out/$3.ppm"; echo "$1 frame $2 -> $out/$3.ppm"; }
grab zerowing 660 title-zerowing
grab zerowing 2400 play-zerowing    # the ship and its pods firing at alien creatures
grab hellfire 600 title-hellfire
grab hellfire 1650 play-hellfire    # the ship launching in front of a battleship
grab outzone-title 1350 title-outzone
grab outzone 1500 play-outzone      # an explosion as the soldier lands
grab truxton 540 title-truxton
grab truxton 1500 play-truxton      # the fighter over a space fortress
