#!/usr/bin/env python3
"""
mkartwork.py - build the pico-bootLoader menu tiles of pico-toaplan.

    tools/capture_footage.sh ~/roms/arcade ~/tmp/toaplan_footage
    tools/mkartwork.py --footage ~/tmp/toaplan_footage --bootloader ../pico-bootLoader/emu/assets

writes DIR/themes/0/toaplan.png (640x480) and DIR/themes/1/toaplan.png
(320x240). Run the bootloader's tools/png2raw.py on the two PNGs afterwards to
build their .444/.555 caches. The screensaver image built into the firmware,
DefaultSS*.c, is made by tools/mkdefaultss.py.

The ROM sets are not part of this project, so neither are pictures of the
games: they are taken from your own ROM sets by the host harness
(tools/capture_footage.sh), then laid out here. The footage folder holds two
PPM pictures for each of the four games, each the game's picture alone (Zero
Wing's and Hellfire's 320x240, Out Zone's and Truxton's upright 240x320):
title-<game>.ppm, its title screen, and play-<game>.ppm, a moment of play.

The tiles follow the two themes of pico-bootLoader, with the geometry of its
tools/make_category_art.py, as a collage of the four games:

    theme 0   640x480: flat ground, a huge ghosted silhouette (a fighter),
              a boxed badge on the left with the four logos one under the
              other, the wordmark TOAPLAN and a rule
    theme 1   320x240: four slanted panels of play, the two horizontal games
              one over the other on the left, the two vertical ones in tall
              panels on the right, white wordmark across the middle

Requires numpy and ffmpeg (with librsvg). From pico-bublbobl's and
pico-system16's tools/mkartwork.py (from pico-robocop2's, pico-robocop's,
pico-tmnt's, pico-rastan's, pico-ddragon's and pico-salamander's, derived
from pico-1943's).
"""

import argparse
import base64
import os
import subprocess
import sys
import tempfile

import numpy as np


def load_footage(footage, name):
    path = os.path.join(footage, name + ".ppm")
    if not os.path.exists(path):
        sys.exit("%s not found - see tools/capture_footage.sh" % path)
    with open(path, "rb") as f:
        data = f.read()
    parts = data.split(b"\n", 3)
    w, h = map(int, parts[1].split())
    return np.frombuffer(parts[3][:w * h * 3], np.uint8).reshape(h, w, 3)


def load_picture(footage, name):
    return load_footage(footage, name)


def write_png(path, img):
    h, w, _ = img.shape
    with tempfile.NamedTemporaryFile(suffix=".ppm", delete=False) as f:
        f.write(b"P6\n%d %d\n255\n" % (w, h))
        f.write(img.tobytes())
        ppm = f.name
    try:
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", ppm, path], check=True)
    finally:
        os.unlink(ppm)


def png_data_uri(img):
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "a.png")
        write_png(path, img)
        with open(path, "rb") as f:
            return "data:image/png;base64," + base64.b64encode(f.read()).decode("ascii")


def rasterise(svg, out_png):
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "tile.svg")
        with open(path, "w") as f:
            f.write(svg)
        subprocess.run(["ffmpeg", "-y", "-v", "error", "-i", path, "-frames:v", "1", "-update", "1",
                        "-pix_fmt", "rgb24", "-compression_level", "9", out_png], check=True)


def decode_png(path):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", path, "-f", "rawvideo", "-pix_fmt", "rgb24", "-"],
                         check=True, capture_output=True).stdout
    probe = subprocess.run(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries",
                            "stream=width,height", "-of", "csv=p=0", path],
                           check=True, capture_output=True, text=True).stdout.strip().split(",")
    w, h = int(probe[0]), int(probe[1])
    return np.frombuffer(raw, np.uint8).reshape(h, w, 3)



# ---------------------------------------------------------------------------
# Theme 0, geometry from pico-bootLoader's tools/make_category_art.py
# ---------------------------------------------------------------------------
T0_W, T0_H = 640, 480
T0_GROUND, T0_TINT = "#4a2380", "#5c3394"
BADGE_X, BADGE_Y, BADGE_W, BADGE_H = 2, 186, 90, 108
BADGE_FRAME = 8
RULE_Y, RULE_TH = 229, 2
DASH_X0, DASH_X1 = 94, 108
TEXT_X, TEXT_BASELINE, TEXT_SIZE = 114, 246, 45
WORDMARK = "TOAPLAN"

# The ghosted silhouette: a fighter, nose up, in a 100x100 box. `knock` is
# punched back out of it in the ground colour: the canopy and a stripe on
# each wing.
SHIP_HULL = (
    '<path d="M50 3 L56 21 L57 40 L93 62 L93 71 L58 63 L57 78 L71 88 L71 95 L50 90 L29 95 L29 88 L43 78 '
    'L42 63 L7 71 L7 62 L43 40 L44 21 Z"/>'
)
SHIP_KNOCK = (
    '<ellipse cx="50" cy="27" rx="3" ry="8"/>'
    '<path d="M60 49 L84 63 L84 66 L60 54 Z"/>'
    '<path d="M40 49 L16 63 L16 66 L40 54 Z"/>'
)
WATERMARK = (500, 330, 320, 35)  # centre x, centre y, box size, rotation

# The badge: the four logos one under the other, on black, from the title
# screens (each a box of the picture: x0, y0, x1, y1). The badge picture's
# size is the aspect of the badge's inside, 74x92. Truxton's logo sits on
# the title screen's green: that colour becomes black.
GAMES = ("zerowing", "hellfire", "outzone", "truxton")
LOGO_BOX = {
    "zerowing": (47, 20, 273, 113),
    "hellfire": (31, 46, 289, 131),
    "outzone": (15, 85, 225, 143),
    "truxton": (7, 27, 234, 118),
}
BADGE_ART_W, BADGE_ART_H = 224, 278
LOGO_GAP = 6
BADGE_GROUND = "#000000"


def shrink(img, f):
    """Area-average img by the factor f (<= 1)."""
    h, w, _ = img.shape
    oh, ow = max(1, int(round(h * f))), max(1, int(round(w * f)))
    ys = (np.arange(oh + 1) * h / oh).astype(int)
    xs = (np.arange(ow + 1) * w / ow).astype(int)
    out = np.zeros((oh, ow, 3), np.uint8)
    for j in range(oh):
        band = img[ys[j]:max(ys[j + 1], ys[j] + 1)].astype(np.float64).mean(axis=0)
        for i in range(ow):
            out[j, i] = band[xs[i]:max(xs[i + 1], xs[i] + 1)].mean(axis=0).round()
    return out


def logo(footage, game):
    pic = load_footage(footage, "title-" + game)
    x0, y0, x1, y1 = LOGO_BOX[game]
    img = pic[y0:y1, x0:x1].copy()
    if game == "truxton":
        # the title screen's ground: its most common colour
        flat = pic.reshape(-1, 3)
        colours, counts = np.unique(flat, axis=0, return_counts=True)
        ground = colours[counts.argmax()]
        img[(np.abs(img.astype(int) - ground.astype(int)).sum(axis=2) < 24)] = 0
    return img


def badge_art(footage):
    art = np.zeros((BADGE_ART_H, BADGE_ART_W, 3), np.uint8)
    cell_h = (BADGE_ART_H - (len(GAMES) - 1) * LOGO_GAP) // len(GAMES)
    logos = []
    for game in GAMES:
        img = logo(footage, game)
        h, w, _ = img.shape
        logos.append(shrink(img, min(1.0, BADGE_ART_W / w, cell_h / h)))
    y = (BADGE_ART_H - sum(l.shape[0] for l in logos) - (len(logos) - 1) * LOGO_GAP) // 2
    for l in logos:
        x = (BADGE_ART_W - l.shape[1]) // 2
        art[y:y + l.shape[0], x:x + l.shape[1]] = l
        y += l.shape[0] + LOGO_GAP
    return art


def theme0_svg(rule_x0, badge=None):
    cx, cy, size, rot = WATERMARK
    s = size / 100.0
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
        f'width="{T0_W}" height="{T0_H}">',
        f'<rect width="{T0_W}" height="{T0_H}" fill="{T0_GROUND}"/>',
        f'<g transform="rotate({rot} {cx} {cy}) translate({cx - size / 2},{cy - size / 2}) scale({s:.5f})">'
        f'<g fill="{T0_TINT}" color="{T0_TINT}">{SHIP_HULL}</g>'
        f'<g fill="{T0_GROUND}" color="{T0_GROUND}">{SHIP_KNOCK}</g></g>',
    ]
    if rule_x0 is None:
        # measuring pass: the wordmark alone
        parts.append(
            f'<rect width="{T0_W}" height="{T0_H}" fill="#000"/>'
            f'<text x="{TEXT_X}" y="{TEXT_BASELINE}" font-family="Liberation Sans" font-weight="bold" '
            f'font-size="{TEXT_SIZE}" letter-spacing="2" fill="#ffffff">{WORDMARK}</text></svg>')
        return "".join(parts)

    ix, iy = BADGE_X + BADGE_FRAME, BADGE_Y + BADGE_FRAME
    iw, ih = BADGE_W - 2 * BADGE_FRAME, BADGE_H - 2 * BADGE_FRAME
    parts.append(
        f'<rect x="{BADGE_X}" y="{BADGE_Y}" width="{BADGE_W}" height="{BADGE_H}" fill="#ffffff"/>'
        f'<rect x="{ix}" y="{iy}" width="{iw}" height="{ih}" fill="{BADGE_GROUND}"/>'
        f'<svg x="{ix}" y="{iy}" width="{iw}" height="{ih}" viewBox="0 0 {BADGE_ART_W} {BADGE_ART_H}" '
        f'preserveAspectRatio="xMidYMid slice"><image xlink:href="{png_data_uri(badge)}" '
        f'width="{BADGE_ART_W}" height="{BADGE_ART_H}"/></svg>')
    parts.append(
        f'<rect x="{DASH_X0}" y="{RULE_Y}" width="{DASH_X1 - DASH_X0}" height="{RULE_TH}" fill="#ffffff"/>'
        f'<text x="{TEXT_X}" y="{TEXT_BASELINE}" font-family="Liberation Sans" font-weight="bold" '
        f'font-size="{TEXT_SIZE}" letter-spacing="2" fill="#ffffff">{WORDMARK}</text>'
        f'<rect x="{rule_x0}" y="{RULE_Y}" width="{637 - rule_x0}" height="{RULE_TH}" fill="#ffffff"/>')
    parts.append("</svg>")
    return "".join(parts)


def theme0_tile(out_png, footage):
    # measure the wordmark's ink, then start the rule 12px after it
    with tempfile.TemporaryDirectory() as d:
        probe = os.path.join(d, "m.png")
        rasterise(theme0_svg(None), probe)
        ink = (decode_png(probe) > 128).any(axis=2)
        cols = np.where(ink.any(axis=0))[0]
        rule_x0 = int(cols.max()) + 12
    rasterise(theme0_svg(rule_x0, badge_art(footage)), out_png)


# ---------------------------------------------------------------------------
# Theme 1: panels 8.5 degrees off vertical, 2px black seams. On the left the
# two horizontal games, whole, one over the other; on the right the two
# vertical games in tall panels.
# ---------------------------------------------------------------------------
T1_W, T1_H = 320, 240
ROW_H = T1_H // 2
# the two slanted seams: x at the top and at the bottom of the tile
SEAMS = ((176, 140), (256, 220))


def seam_x(k, y):
    top, bottom = SEAMS[k]
    return top + (bottom - top) * y / T1_H


# the panels: the game, its polygon, and for the tall panels the x in the
# upright 240-pixel picture to put in the middle of the panel
PANELS = (
    ("zerowing", [(0, 0), (SEAMS[0][0], 0), (seam_x(0, ROW_H), ROW_H), (0, ROW_H)], None),
    ("hellfire", [(0, ROW_H), (seam_x(0, ROW_H), ROW_H), (SEAMS[0][1], T1_H), (0, T1_H)], None),
    ("outzone", [(SEAMS[0][0], 0), (SEAMS[1][0], 0), (SEAMS[1][1], T1_H), (SEAMS[0][1], T1_H)], 120),
    ("truxton", [(SEAMS[1][0], 0), (T1_W, 0), (T1_W, T1_H), (SEAMS[1][1], T1_H)], 85),
)
T1_TEXT_Y, T1_TEXT_SIZE, T1_STROKE = 132, 33, "#101820"


def theme1_tile(out_png, footage):
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
        f'width="{T1_W}" height="{T1_H}"><defs>',
    ]
    for k, (_, pts, _) in enumerate(PANELS):
        parts.append(f'<clipPath id="p{k}"><polygon points="'
                     + " ".join(f"{x:.2f},{y}" for x, y in pts) + '"/></clipPath>')
    parts.append(f'</defs><rect width="{T1_W}" height="{T1_H}" fill="#000"/>')
    for k, (game, pts, focus) in enumerate(PANELS):
        pic = load_footage(footage, "play-" + game)
        h, w, _ = pic.shape
        xs = [x for x, _ in pts]
        ys = [y for _, y in pts]
        if focus is None:
            # the whole picture, as wide as the panel at its widest, its
            # middle in the middle of the row
            pw = max(xs)
            ph = h * pw / w
            x, y = 0, (min(ys) + max(ys)) / 2 - ph / 2
        else:
            # the whole height; the picture's column `focus` in the middle
            # of the panel, as long as the picture still covers it
            ph = T1_H
            pw = w * ph / h
            s = ph / h
            cx = sum(xs) / len(xs)
            x = min(max(cx - focus * s, max(xs) - pw), min(xs))
            y = 0
        parts.append(f'<g clip-path="url(#p{k})"><image xlink:href="{png_data_uri(pic)}" x="{x:.2f}" '
                     f'y="{y:.2f}" width="{pw:.2f}" height="{ph:.2f}" preserveAspectRatio="none"/></g>')
    seams = "".join(f"M{top} 0L{bottom} {T1_H}" for top, bottom in SEAMS)
    parts.append(f'<g stroke="#000" stroke-width="2" fill="none"><path d="{seams}'
                 f'M0 {ROW_H}H{seam_x(0, ROW_H):.2f}"/></g>')
    parts.append(
        f'<text x="{T1_W // 2}" y="{T1_TEXT_Y}" text-anchor="middle" font-family="Liberation Sans Narrow" '
        f'font-weight="bold" font-style="italic" font-size="{T1_TEXT_SIZE}" letter-spacing="1" '
        f'fill="#ffffff" stroke="{T1_STROKE}" stroke-width="3" paint-order="stroke fill">{WORDMARK}</text>')
    parts.append("</svg>")
    rasterise("".join(parts), out_png)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--footage", metavar="DIR", required=True, help="frames from tools/capture_footage.sh")
    ap.add_argument("--bootloader", metavar="DIR", required=True, help="pico-bootLoader emu/assets directory")
    args = ap.parse_args()

    for theme, make in (("0", theme0_tile), ("1", theme1_tile)):
        path = os.path.join(args.bootloader, "themes", theme, "toaplan.png")
        make(path, args.footage)
        print("wrote", path)
    return 0


if __name__ == "__main__":
    sys.exit(main())
