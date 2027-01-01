"""What the shared make_skin.py needs to know about Keyz."""
NAME = "Keyz"
PARAMS = ["Level", "Dry", "Keys", "Ctrl 1", "Ctrl 2", "Voice", "Engage", "Tone", "Strike", "Drive", "Attack", "Chorus", "Space", "Spread",
          "Slip", "Bleed", "Crack", "Clock", "Hum", "Cross", "Tines", "Bend"]
SELECT, TWO_MODELS = "Voice", False
VOICES = ["Bright Tine", "Reed", "Phase Case", "Marimba", "Stage 88", "Tri Chorus", "Vibes", "Perc Organ", "Steel Drum"]
KEY_TEXT = [[v.upper() for v in VOICES]]
CHOICES = {"Voice": VOICES, "Tines": ["Stock", "Worn", "Hot"], "Engage": ["Bypassed", "Engaged"], "Bend": ["Off", "On"]}
BOOLS = ["Engage", "Bend"]
TITLES = ["PEDAL", "VOICE", "OURS: TONE", "OURS: AIR"]
NAMES = {"Dry": "DRY VOL", "Keys": "KEYS VOL", "Voice": "VOICE", "Level": "LEVEL", "Tone": "TONE", "Strike": "STRIKE", "Drive": "DRIVE",
         "Attack": "ATTACK", "Chorus": "CHORUS", "Space": "SPACE", "Spread": "SPREAD"}
CAPTIONS = {"Ctrl 1": ["1: BASS", "1: TREM", "1: BELL", "1: CHORUS", "1: TREM", "1: CHORUS", "1: MALLET", "1: DRAWBARS", "1: CHORUS"],
            "Ctrl 2": ["2: BELL", "2: SPEED", "2: PHASE", "2: SPEED", "2: SPEED", "2: SPEED", "2: TREM", "2: ROTARY", "2: SPEED"]}
CAPTIONS = {k: ["CTRL " + t for t in v] for k, v in CAPTIONS.items()}
LAYOUT = [["Dry", "Keys", "Ctrl 1", "Ctrl 2"], ["Voice"], ["Level", "Tone", "Strike", "Drive"], ["Attack", "Chorus", "Space", "Spread"]]
QCOLS = [LAYOUT[0], ["Voice", "Engage"], LAYOUT[2], LAYOUT[3]]
PROGRAM_COLS = [LAYOUT[0], ["Voice", "Tone", "Strike", "Drive"], ["Level", "Attack", "Chorus", "Space"]]
DECK_HI, DECK_LO = (40, 38, 40), (14, 13, 15)
LINE, TEXT, SOFT, ACCENT = (214, 48, 44), (246, 245, 242), (190, 186, 180), (255, 128, 30)
LED_GLOW, LED_CORE, LED_HOT = (255, 122, 24), (255, 132, 20), (255, 232, 150)
DECK_KNOB = "black"
DEMO = {"Dry": 25, "Keys": 85, "Ctrl 1": 50, "Ctrl 2": 50, "Voice": 0, "Engage": 1, "Tone": 50, "Strike": 50, "Drive": 0, "Attack": 0,
        "Chorus": 0, "Space": 12, "Spread": 60}
DEMO_TEXT = {"Level": "+0.0 dB", "Dry": "25 %", "Keys": "85 %", "Ctrl 1": "50 %", "Ctrl 2": "50 %", "Voice": "Bright Tine", "Engage": "Engaged",
             "Tone": "Flat", "Strike": "50 %", "Drive": "Off", "Attack": "3 ms", "Chorus": "Off", "Space": "12 %", "Spread": "60 %"}
