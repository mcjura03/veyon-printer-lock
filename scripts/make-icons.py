#!/usr/bin/env python3
# Zeichnet die drei 128x128-Symbole des PrinterControl-Plugins (eigene Grafiken).
#
# Copyright (c) 2026 Julian Rahn [mcjura03]
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Aufruf: scripts/make-icons.py src/printercontrol   (benötigt python3-pil)
import sys
from PIL import Image, ImageDraw

S = 4  # supersampling factor
W = 128 * S


def r(*v):
    return [x * S for x in v]


def printer(d):
    # paper tray (back)
    d.rounded_rectangle(r(34, 14, 94, 52), radius=3 * S, fill=(250, 250, 250), outline=(120, 130, 140), width=3 * S)
    for y in (24, 32, 40):
        d.line(r(44, y, 84, y), fill=(170, 180, 190), width=2 * S)
    # body
    d.rounded_rectangle(r(10, 44, 118, 96), radius=10 * S, fill=(70, 90, 110), outline=(45, 60, 75), width=3 * S)
    d.rounded_rectangle(r(10, 44, 118, 60), radius=10 * S, fill=(95, 118, 140))
    # status led
    d.ellipse(r(96, 66, 104, 74), fill=(120, 220, 140))
    # output slot + printed sheet
    d.rectangle(r(28, 84, 100, 90), fill=(35, 45, 55))
    d.rectangle(r(34, 88, 94, 116), fill=(255, 255, 255), outline=(120, 130, 140), width=3 * S)
    for y in (98, 106):
        d.line(r(42, y, 86, y), fill=(170, 180, 190), width=2 * S)


def badge_lock(d):
    d.ellipse(r(66, 62, 126, 122), fill=(200, 40, 40), outline=(255, 255, 255), width=4 * S)
    # shackle
    d.arc(r(84, 70, 108, 96), start=180, end=360, fill=(255, 255, 255), width=5 * S)
    d.line(r(86, 83, 86, 92), fill=(255, 255, 255), width=5 * S)
    d.line(r(106, 83, 106, 92), fill=(255, 255, 255), width=5 * S)
    # body
    d.rounded_rectangle(r(80, 88, 112, 112), radius=3 * S, fill=(255, 255, 255))
    d.ellipse(r(93, 95, 99, 101), fill=(200, 40, 40))
    d.rectangle(r(95, 99, 97, 106), fill=(200, 40, 40))


def badge_check(d):
    d.ellipse(r(66, 62, 126, 122), fill=(40, 160, 70), outline=(255, 255, 255), width=4 * S)
    d.line(r(80, 93, 92, 105), fill=(255, 255, 255), width=7 * S)
    d.line(r(90, 105, 112, 79), fill=(255, 255, 255), width=7 * S)


def make(path, badge=None):
    img = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    printer(d)
    if badge:
        badge(d)
    img.resize((128, 128), Image.LANCZOS).save(path)


if __name__ == "__main__":
    out = sys.argv[1]
    make(f"{out}/printer.png")
    make(f"{out}/printer-locked.png", badge_lock)
    make(f"{out}/printer-unlocked.png", badge_check)
