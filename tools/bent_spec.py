"""bent_spec.py - Keyz BENT page (REV GC-229): tobacco solder mask, a tuning-fork tine and its pickup.

Q-Links in COLUMNS: Bank 1 = Slip, Bleed, Crack, Clock; Bank 2 = Hum, Cross, Tines, Bend.
"""
import math

from PIL import Image, ImageDraw

import bent_board as bb

bb.MASKS.setdefault("tobacco", dict(sub=(44, 22, 12), pour=(104, 54, 28), hi=(126, 68, 36), hi2=(160, 94, 54), hatch=(152, 86, 48),
                                    panel=(30, 15, 9), line=(250, 242, 228), dim=(226, 206, 182), edge=(38, 18, 10), bevel=(134, 76, 42)))

_mascot_mask = bb.mascot_mask


def _mascot(kind, x, y, s=1.0):
    if kind != "own":
        return _mascot_mask(kind, x, y, s)
    m = Image.new("L", (bb.W * bb.K, bb.H * bb.K), 0)
    d = ImageDraw.Draw(m)
    extras, dots = [], []

    def T(px, py):
        return (x + px * s, y + py * s)

    d.rounded_rectangle(bb.pts([T(10, 40), T(190, 62)]), radius=int(10 * s * bb.K), fill=255)
    d.rounded_rectangle(bb.pts([T(10, 104), T(160, 118)]), radius=int(7 * s * bb.K), fill=255)
    d.rounded_rectangle(bb.pts([T(4, 40), T(44, 150)]), radius=int(12 * s * bb.K), fill=255)
    bb._ell(d, *T(24, 94), 9 * s, 9 * s, 0)
    d.rounded_rectangle(bb.pts([T(178, 86), T(214, 138)]), radius=int(6 * s * bb.K), fill=255)
    for k in range(6):
        extras.append(([T(178, 92 + 8 * k), T(214, 92 + 8 * k)], 1.6))
    for r in (12, 22, 32):
        extras.append(([T(160 + r * math.cos(a * math.pi / 20), 111 - 14 - r * math.sin(a * math.pi / 20)) for a in range(4, 17)], 1.6))
    return m, extras, dots


bb.mascot_mask = _mascot
COL_X = (40, 962)
ROW_Y = (44, 186, 328, 470)
bb.slot_box = lambda row, col: (COL_X[row], ROW_Y[col], bb.SLOT_W, bb.SLOT_H)
bb.qlink_rects = lambda: ["%d %d %d %d" % (x - 6, ROW_Y[0] - 6, bb.SLOT_W + 12, ROW_Y[3] + bb.SLOT_H - ROW_Y[0] + 12) for x in COL_X]
bb.SLOT_X = list(COL_X)


def qlink_columns(spec):
    return [[c["param"] for c in spec["top"]], [c["param"] for c in spec["bottom"]]]


LPAD, RPAD = bb.SLOT_W + 14, -14
lpad = lambda k: (COL_X[0] + LPAD, ROW_Y[k] + bb.SLOT_H + 14)
rpad = lambda k: (COL_X[1] + RPAD, ROW_Y[k] - 14)

U1, U2, U3 = (470, 112), (792, 112), (818, 240)
X1, RV1, BATT, JMP, CONTACTS = (424, 268), (420, 408), (742, 466), (560, 486), ((868, 342), (920, 342))


def parts(d, lyr):
    _ = lyr
    bb.dip(d, U1[0], U1[1], 8, 120, 58, ["TINE BANK", "9 PARTIALS"], print_size=14)
    bb.silk_text(d, (U1[0] - 94, U1[1] + 20), "U1", 14)
    bb.dip(d, U2[0], U2[1], 16, 150, 58, ["STRIKE", "HAMMERS"], print_size=14)
    bb.silk_text(d, (U2[0] + 92, U2[1] + 20), "U2", 14)
    bb.dip(d, U3[0], U3[1], 8, 112, 58, ["TREMOLO", "SPEED"], print_size=14)
    bb.silk_text(d, (U3[0] - 90, U3[1] + 20), "U3", 14)
    bb.ldr(d, X1[0], X1[1], 24)
    bb.silk_text(d, (X1[0] - 22, X1[1] + 30), "LDR1", 13)
    bb.film_box(d, 612, 424, 70, 34, "0.1", (184, 36, 40))
    bb.trimpot(d, RV1[0], RV1[1], 28, 55)
    bb.silk_text(d, (RV1[0] + 22, RV1[1] - 8), "RV1", 13)
    bb.battery_9v(d, BATT[0], BATT[1], 150, 84)
    for c in CONTACTS:
        bb.body_contact(d, c[0], c[1])
    for k in range(3):
        bb.silk_rect(d, (JMP[0] + k * 34, JMP[1] - 10, JMP[0] + 24 + k * 34, JMP[1] + 10), r=3)
    bb.silk_text(d, (JMP[0] - 12, JMP[1] + 16), "JP1 STOCK WORN HOT", 12)


def _l(k, name, to):
    return dict(kind="knob", param=name, name=name, pad_dx=LPAD, to=to, path=bb.route_hv(lpad(k), to))


def _r(k, name, to):
    return dict(kind="knob", param=name, name=name, pad_dx=RPAD, to=to, path=bb.route_hv(rpad(k), to))


SPEC = dict(
    mask="tobacco",
    title="KEYZ",
    rev="REV GC-229",
    mascot=("own", 520, 200, 0.98),
    seed=229,
    top=[_l(0, "Slip", (U1[0] - 58, U1[1] + 24)), _l(1, "Bleed", (X1[0] - 30, X1[1])), _l(2, "Crack", (RV1[0] - 14, RV1[1])),
         dict(kind="knob", param="Clock", name="Clock")],
    bottom=[_r(0, "Hum", (CONTACTS[1][0], CONTACTS[1][1] - 12)), _r(1, "Cross", (U3[0] + 64, U3[1])),
            dict(kind="seg", param="Tines", name="Tines", options=["Stock", "Worn", "Hot"]),
            dict(kind="toggle", param="Bend", name="BEND")],
    traces=[[(U1[0] + 64, U1[1]), (U2[0] - 80, U2[1])], [(U2[0], U2[1] + 36), (U2[0], U3[1] - 36)],
            [(U1[0], U1[1] + 36), (U1[0], X1[1] - 34)],
            [(BATT[0] + 60, BATT[1]), (BATT[0] + 60, BATT[1] - 30), (RV1[0], BATT[1] - 30), (RV1[0], RV1[1] - 14)]],
    parts=parts,
    tape=[(500, 474, 68, 20, 6, 149)],
    wires=[((U1[0] + 36, U1[1] + 30), (U1[0] + 72, U1[1] + 76), (U1[0] + 120, U1[1] + 50), (U2[0] - 60, U2[1] + 28), (60, 140, 230))],
    leads=[((U3[0] - 40, U3[1] + 32), (X1[0] + 30, X1[1] + 6), 60, 20, (220, 44, 44), 50)],
    glue=[(RV1[0] + 12, RV1[1] + 14, 16, 10)],
    kapton=[],
    sticker=(634, 70),
    notes=[(366, 322, "keys run together", 19, -4), (556, 166, "reed is cracked", 19, 3), (474, 528, "worn tines", 19, 2), (850, 302, "mains hum", 19, -3)],
    arrows=[[(900, 566), (922, 556), (946, 544)]],
    skulls=[(1150, 120, 10)],
    stars=[(362, 236), (944, 506)],
    tag=(836, 404),
    legend=(430, 560),
)

PRODUCT = "Keyz"
TABS = ["PEDAL", "BENT"]
ACTIVE = 1
DEMO = {"Slip": (0.3, "30 %"), "Bleed": (0.25, "25 %"), "Crack": (0.4, "40 %"), "Clock": (0.0, "Off"), "Hum": (0.15, "15 %"), "Cross": (0.45, "45 %"), "Tines": (1, ""), "Bend": (1, "")}
