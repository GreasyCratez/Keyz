"""Keyz: the flat print of the pedal's top face (white box, gloss black plate, red border, stacked outline letters).

    python tools/face_paint.py -> tools/chassis/face.png

Ours: the rings round the LED are a record with its grooves, and the piano wears a strip of record labels; our mark.
"""
import math
import os

from PIL import Image, ImageChops, ImageDraw

import face_geom as G
from lettering import (HERE, PS, FONT_GEO, FONT_JURA, geo, glyph_lines, keyboard, mark, neon, power_mark, rgba, stroke, text_rot90,
                       vfont, wide_text)

OUT = os.path.join(HERE, "chassis")
PLATE, WHITE, RED, LINE = (14, 14, 16), (246, 245, 242), (226, 36, 34), (206, 204, 200)
VOICES = ["BRIGHT TINE", "REED", "PHASE CASE", "MARIMBA", "STAGE 88", "TRI CHORUS", "VIBES", "PERC ORGAN", "STEEL DRUM"]


def piano(im):
    lay = Image.new("RGBA", im.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(lay)
    ux, uy = (0.84, -0.50), (0.36, 0.56)
    o = (92, 486)
    L = 250
    back = lambda a, h: ((o[0] + a * ux[0] - h * 0.34) * PS, (o[1] + a * ux[1] - h * 0.66) * PS)
    lid = [back(0, 0), back(L, 0), back(L, 56), back(0, 56)]
    d.polygon(lid, fill=rgba(PLATE))
    for h in range(3, 56, 3):                                     # engraved shading on the lid
        d.line([back(2 + h * 0.5, h), back(L - 2, h)], fill=rgba(LINE, 60 + 2 * h), width=int(0.9 * PS))
    d.line(lid + lid[:1], fill=rgba(WHITE), width=int(1.6 * PS))
    rail = [back(0, 0), back(L, 0), back(L, 15), back(0, 15)]
    d.polygon(rail, fill=rgba(WHITE))
    for k in range(6):
        x, y = back(16 + k * 15, 7.5)
        for r, c in ((5.0, PLATE), (1.8, WHITE)):
            d.ellipse([x - r * PS, y - r * PS * 0.9, x + r * PS, y + r * PS * 0.9], fill=rgba(c))
    keyboard(d, o, ux, uy, L, 50, 24, rgba(WHITE), rgba(PLATE), rgba(PLATE), 1.0)
    f = lambda a, b, h=0: ((o[0] + a * ux[0] + b * uy[0]) * PS, (o[1] + a * ux[1] + b * uy[1] + h) * PS)
    front = [f(0, 50), f(L, 50), f(L, 50, 15), f(0, 50, 15)]
    d.polygon(front, fill=rgba(PLATE)); d.line(front + front[:1], fill=rgba(WHITE), width=int(1.6 * PS))
    side = [back(0, 56), f(0, 0), f(0, 50), f(0, 50, 15), f(-5, 20, 14), back(-5, 50)]
    d.line(side, fill=rgba(WHITE), width=int(1.6 * PS))
    clip = Image.new("L", im.size, 0)
    ImageDraw.Draw(clip).polygon([(40 * PS, 330 * PS), (306 * PS, 348 * PS), (306 * PS, 560 * PS), (40 * PS, 560 * PS)], fill=255)
    lay.putalpha(ImageChops.multiply(lay.getchannel("A"), clip))
    im.alpha_composite(lay)


def paint():
    W, H = G.FW, G.FH
    im = Image.new("RGBA", (W * PS, H * PS), G.ENAMEL + (255,))
    d = ImageDraw.Draw(im, "RGBA")
    d.rounded_rectangle([20 * PS, 20 * PS, (W - 20) * PS, (H - 20) * PS], radius=26 * PS, fill=rgba(PLATE))
    d.rounded_rectangle([27 * PS, 27 * PS, (W - 27) * PS, (H - 27) * PS], radius=20 * PS, outline=rgba(RED), width=int(3.4 * PS))
    for x, a, b in ((28.5, 236, 478), (W - 28.5, 272, 346)):
        d.rectangle([(x - 7) * PS, a * PS, (x + 7) * PS, b * PS], fill=rgba(PLATE))
    for v, s in ((262, "DRY"), (350, "OUTPUT"), (444, "KEYS")):
        text_rot90(im, (29.5, v), s, geo(13.5), WHITE)
    for a, b in ((284, 308), (392, 414)):
        d.line([(28.5 * PS, a * PS), (28.5 * PS, b * PS)], fill=rgba(RED), width=int(3.4 * PS))
    text_rot90(im, (W - 29.5, 309), "INPUT", geo(13.5), WHITE)
    power_mark(d, 246, 46, WHITE)

    lu, lv = G.LED
    for r in (18, 25, 32, 39, 46):
        d.ellipse([(lu - r) * PS, (lv - r) * PS, (lu + r) * PS, (lv + r) * PS], outline=rgba(LINE, 130), width=int(1.1 * PS))
    for cx, cy, r in ((312, 200, 9), (322, 220, 7)):
        d.ellipse([(cx - r) * PS, (cy - r) * PS, (cx + r) * PS, (cy + r) * PS], outline=rgba(LINE, 130), width=int(1.1 * PS))
    piano(im)

    nine = glyph_lines("9", 154, 210, 42, 208, 21)
    neon(im, nine, [(39, WHITE), (34, PLATE)])
    body, hatch = Image.new("L", im.size, 0), Image.new("L", im.size, 0)
    for ln in nine:
        stroke(ImageDraw.Draw(body), ln, 32, 255)
    dh = ImageDraw.Draw(hatch)
    for k in range(-60, 320, 5):                                  # ruled shading, heavier toward the foot
        dh.line([(120 * PS, (190 + k + 60) * PS), (240 * PS, (190 + k) * PS)], fill=int(40 + 130 * min(1, max(0, k / 240))), width=PS)
    im.paste(Image.new("RGBA", im.size, rgba(WHITE)), (0, 0), ImageChops.multiply(body, hatch))

    f = vfont(FONT_GEO, 62 * PS, 900)
    for k, ch in enumerate("KEYZ"):
        w = f.getlength(ch) / PS
        wide_text(im, (48, 236 + k * 59), ch, f, 66.0 / (w + 9.6), PLATE, WHITE, 2.4)
    d = ImageDraw.Draw(im, "RGBA")
    fj = vfont(FONT_JURA, 19.5 * PS, 700)
    for k, s in enumerate(("electric", "piano", "machine")):
        d.text((232 * PS, (289 + k * 18) * PS), s, font=fj, fill=rgba(WHITE), anchor="lm", stroke_width=1)

    f = geo(16.5)
    for s, u in (("DRY", 69), ("VOL", 128), ("KEYS", 187), ("CTRL 1", 305), ("CTRL 2", 423)):
        d.text((u * PS, 164 * PS), s, font=f, fill=rgba(WHITE), anchor="mm")
    cu, cv = G.KNOBS["Voice"][:2]
    for k in range(9):
        a = math.radians(-G.SWEEP / 2 + G.SWEEP / 8 * k)
        d.text(((cu + math.sin(a) * G.NUM_R) * PS, (cv - 7 - math.cos(a) * (G.NUM_R + 4)) * PS), str(k + 1), font=geo(15), fill=rgba(WHITE), anchor="mm")
    d.rectangle([(G.LIST_U - 6) * PS, (G.LIST_V - 2) * PS, (G.LIST_U + G.LIST_W) * PS, (G.LIST_V + 9 * G.LIST_PITCH) * PS], fill=rgba(PLATE))
    for k, s in enumerate(VOICES):
        v = G.LIST_V + k * G.LIST_PITCH
        d.text(((G.LIST_U + 5) * PS, (v + 9.5) * PS), str(k + 1), font=geo(13.5, 700), fill=rgba(WHITE), anchor="mm")
        d.text(((G.LIST_U + 16) * PS, (v + 9.5) * PS), s, font=geo(13.5, 700), fill=rgba(WHITE), anchor="lm")
        d.line([((G.LIST_U - 4) * PS, (v + 19.6) * PS), ((G.LIST_U + G.LIST_W) * PS, (v + 19.6) * PS)], fill=rgba(RED), width=int(1.5 * PS))
    mark(im, 352, 540, 112, WHITE)
    return im.convert("RGB")


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    paint().save(os.path.join(OUT, "face.png"))
