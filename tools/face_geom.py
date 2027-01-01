"""Keyz face geometry, shared by face_paint.py, render_pedal.py and make_skin.py (u right, v down, in face units)."""
FW, FH = 492, 616
PED_W = 4.0
PED_L = PED_W * FH / FW
PED_H = 1.45
UNIT = PED_W / FW


def model_xy(u, v):
    return (u - FW / 2.0) * UNIT, (FH / 2.0 - v) * UNIT


ENAMEL = (238, 238, 234)
PALE = (238, 238, 233)
LED_COL = (190, 84, 16)
FACES = [("face.png", "pedal.png")]
KNOBS = {"Dry": (69, 98, 41, 0.46, "black"), "Keys": (187, 98, 41, 0.46, "black"), "Ctrl 1": (305, 98, 41, 0.46, "black"),
         "Ctrl 2": (423, 98, 41, 0.46, "black"), "Voice": (394, 260, 40, 0.48, "pale")}
NUM_R, SWEEP = 58.0, 240.0
LED, LED_R = (262.0, 232.0), 11.0
STOMPS = {"Engage": (266.0, 448.0)}
LIST_U, LIST_V, LIST_PITCH, LIST_W = 318.0, 338.0, 21.6, 134.0
PIPS = [(LIST_U + LIST_W - 7.0, LIST_V + k * LIST_PITCH + 9.5) for k in range(9)]
JACKS_LEFT, JACKS_RIGHT = (330.0, 440.0), (300.0,)
