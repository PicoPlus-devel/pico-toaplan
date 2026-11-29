#!/usr/bin/env bash
# Makes the screenshots of the README (docs/screenshots/*.png) from your own
# ROM sets with the host harness:
#
#   hosttest/build.sh
#   tools/screenshots.sh <romroot>   # the folder with ZEROWING, HELLFIRE, OUTZONE and TRUXTON
#
# For each game the title of the attract mode, then two pictures of the game
# played with scripted input (a coin, start, then left and right, firing and
# now and then button 2). The picture alone, doubled: Zero Wing's and
# Hellfire's 320x240 raster, Out Zone and Truxton upright (240x320), as the
# board shows them with Tate off. The frames were chosen with zerowing (2P
# set), hellfire (2P set), outzone and truxton; another version may show
# something else at the same frame.
#
# From pico-bublbobl's tools/screenshots.sh.
set -euo pipefail
cd "$(dirname "$0")/.."
ROMROOT=${1:?usage: tools/screenshots.sh <romroot>}
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
mkdir -p docs/screenshots "$OUT/zw" "$OUT/hf" "$OUT/oz" "$OUT/ozt" "$OUT/tx"
PLAY="--coin 1000 --start 1100 --play 1200"
# --view: 0 the raster as it is, 2 upright
./hosttest/tp_host "$ROMROOT" zerowing 2401 60 "$OUT/zw" --view 0 $PLAY > /dev/null 2>&1
./hosttest/tp_host "$ROMROOT" hellfire 2251 150 "$OUT/hf" --view 0 $PLAY > /dev/null 2>&1
./hosttest/tp_host "$ROMROOT" outzone 1651 150 "$OUT/oz" --view 2 $PLAY > /dev/null 2>&1
# Out Zone's title comes after frame 1000: its attract mode without a coin
./hosttest/tp_host "$ROMROOT" outzone 1351 150 "$OUT/ozt" --view 2 > /dev/null 2>&1
./hosttest/tp_host "$ROMROOT" truxton 2101 60 "$OUT/tx" --view 2 $PLAY > /dev/null 2>&1
shot() { # <dir> <frame> <name>
  local f
  f=$(printf '%s/%s/view_%05d' "$OUT" "$1" "$2")
  python3 hosttest/ppm2png.py --x2 "$f.ppm" > /dev/null
  mv "$f.png" "docs/screenshots/$3.png"
}
shot zw 660 zerowing-title
shot zw 1500 zerowing-play1
shot zw 2400 zerowing-play2
shot hf 600 hellfire-title
shot hf 1650 hellfire-play1
shot hf 2250 hellfire-play2
shot ozt 1350 outzone-title
shot oz 1500 outzone-play1
shot oz 1650 outzone-play2
shot tx 540 truxton-title
shot tx 1500 truxton-play1
shot tx 2100 truxton-play2
ls -l docs/screenshots
