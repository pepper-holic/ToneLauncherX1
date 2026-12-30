"""Bass amps, see layouts.py"""
from layouts import BLUE, GREEN, RED, WHITE, Head

CASE = (6, 6, 391, 127)
BLACK, TOLEX, DARK = (28, 28, 30), (34, 34, 36), (40, 38, 34)
HEADS = {
    "ampgchrm": Head("Amp Egg", "script", (240, 242, 246), "case", TOLEX, (
        ("strip", 18, 16, 379, 56, (208, 210, 214)), ("cloth", 18, 60, 379, 117, "diamonds", (30, 31, 34), (96, 98, 104)), ("outline", 17, 59, 380, 118, (196, 198, 202)),
        ("jack", 33, 28), ("jack", 33, 44), ("jack", 49, 28), ("jack", 49, 44), ("knobs", 86, 296, 36, 7, 21, "black"), ("rocker", 326, 36), ("rocker", 343, 36), ("lamp", 364, 36, RED),
        ("name", 100, 70, 297, 108)), place=CASE, marks=DARK),
    "ampgvr": Head("Amp Egg VR", "script", (244, 244, 246), "case", TOLEX, (
        ("strip", 18, 16, 379, 62, (206, 212, 220)), ("strip", 22, 21, 92, 57, (92, 158, 214)), ("strip", 306, 21, 375, 57, (92, 158, 214)),
        ("cloth", 18, 66, 379, 117, "ribbed", (78, 80, 86), (30, 30, 33)), ("outline", 17, 65, 380, 118, (214, 216, 220)),
        ("jack", 40, 31), ("jack", 40, 47), ("jack", 72, 31), ("jack", 72, 47), ("knobs", 116, 284, 39, 6, 22, "silver"), ("rocker", 326, 39), ("rocker", 345, 39), ("lamp", 363, 39, RED),
        ("badge", 28, 74, 190, 109)), place=CASE, marks=DARK),
    "ampgcl": Head("Amp Egg CL", "script", (244, 244, 246), "case", (30, 30, 32), (
        ("strip", 18, 16, 379, 54, (24, 24, 26), "paint"), ("outline", 18, 16, 379, 54, (150, 152, 156)), ("cloth", 18, 58, 379, 117, "perforated", (40, 40, 43), (0, 0, 0)), ("outline", 17, 57, 380, 118, (226, 228, 232)),
        ("jack", 34, 35), ("jack", 50, 35), ("knobs", 82, 270, 35, 8, 18, "black"), ("rocker", 304, 35), ("rocker", 321, 35), ("rocker", 338, 35), ("lamp", 362, 35, RED),
        ("badge", 28, 72, 190, 109)), place=CASE),
    "ampgpro": Head("Amp Egg Pro", "script", (240, 242, 246), "rack", (42, 43, 46), (
        ("strip", 56, 29, 168, 73, (128, 131, 137)), ("eq", 68, 156, 34, 68, 9, WHITE), ("name", 184, 30, 344, 72),
        ("strip", 50, 80, 347, 108, (138, 142, 148)), ("jack", 62, 94), ("knobs", 86, 274, 94, 9, 17, "black"), ("rocker", 304, 94), ("rocker", 321, 94), ("lamp", 338, 94, RED)), place=(12, 21, 385, 115)),
    "gallien": Head("GALLEON CRUISER", "wide", (240, 240, 240), "rack", (32, 33, 36), (
        ("name", 54, 36, 226, 56), ("lamp", 300, 46, RED), ("toggle", 320, 48), ("toggle", 334, 48), ("strip", 50, 66, 347, 70, (170, 172, 176)),
        ("jack", 62, 88), ("knobs", 86, 336, 88, 11, 18, "black")), place=(12, 27, 385, 109)),
    "aguilar": Head("Eagle Air", "serif", (22, 22, 24), "rack", (200, 202, 206), (
        ("name", 124, 29, 274, 66), ("rocker", 326, 46), ("jack", 56, 87), ("knobs", 78, 270, 87, 9, 17, "black"), ("toggle", 292, 89), ("toggle", 306, 89), ("lamp", 326, 87, BLUE)), "brushed", (12, 21, 385, 111), DARK),
    "markbass": Head("BOOKMARK", "wide", (24, 22, 18), "box", BLACK, (
        ("strip", 44, 30, 353, 68, (250, 190, 24), "paint"), ("name", 60, 36, 226, 62), ("eq", 262, 336, 37, 61, 5, (40, 34, 20)),
        ("jack", 56, 94), ("knobs", 84, 306, 94, 8, 22, "gold"), ("lamp", 336, 94, BLUE)), place=(32, 20, 365, 119)),
    "msasubwy": Head("MESSY SUBWAY", "plain", (240, 240, 240), "box", (30, 30, 32), (
        ("cloth", 58, 30, 339, 66, "perforated", (52, 52, 56), (0, 0, 0)), ("badge", 132, 34, 265, 62), ("jack", 60, 93), ("toggle", 78, 95), ("knobs", 100, 296, 93, 8, 20, "black"), ("rocker", 322, 93), ("lamp", 340, 93, BLUE)), "hammered", (40, 20, 357, 119)),
    "swr": Head("SWIRL", "tall", (250, 250, 250), "rack", (26, 26, 28), (
        ("strip", 284, 27, 344, 107, (196, 30, 34), "paint"), ("name", 288, 50, 340, 84), ("jack", 56, 48), ("jack", 56, 86), ("knobs", 80, 250, 48, 8, 18, "black"), ("knobs", 80, 250, 86, 8, 18, "black"), ("lamp", 270, 48, RED), ("toggle", 270, 88)), place=(12, 21, 385, 113)),
    "ashdown": Head("Ash Town", "serif", (24, 28, 34), "case", (30, 30, 32), (
        ("strip", 20, 20, 377, 113, (132, 156, 178)), ("meter", 32, 28, 102, 68), ("name", 122, 28, 262, 64), ("eq", 284, 362, 30, 66, 7, BLUE),
        ("jack", 40, 91), ("toggle", 60, 93), ("knobs", 88, 320, 91, 9, 21, "black"), ("rocker", 356, 91)), place=(6, 8, 391, 125), marks=DARK),
    "hartke": Head("HEART KEY", "wide", (246, 246, 248), "case", (28, 28, 30), (
        ("cloth", 20, 20, 377, 62, "perforated", (40, 40, 44), (0, 0, 0)), ("name", 112, 27, 285, 56), ("strip", 20, 66, 377, 113, (158, 176, 204)),
        ("jack", 36, 90), ("knobs", 62, 126, 90, 3, 20, "black"), ("strip", 146, 70, 268, 109, (28, 30, 36), "paint"), ("eq", 156, 258, 75, 104, 10, WHITE), ("knobs", 292, 326, 90, 2, 20, "black"), ("rocker", 360, 90, (150, 30, 26))), place=(6, 8, 391, 125), marks=DARK),
    "trace": Head("Green Line", "wide", (148, 239, 90), "case", (34, 38, 36), (
        ("strip", 20, 20, 377, 113, (22, 26, 25), "paint"), ("outline", 24, 24, 373, 109, (80, 184, 60)), ("name", 36, 30, 184, 58), ("eq", 206, 358, 32, 72, 11, GREEN),
        ("jack", 42, 90), ("knobs", 74, 180, 86, 4, 23, "silver"), ("toggle", 212, 94), ("toggle", 232, 94), ("toggle", 252, 94), ("knobs", 296, 296, 92, 1, 21, "silver"), ("rocker", 326, 91), ("lamp", 350, 91, GREEN)), place=(6, 8, 391, 125)),
    "rack": Head("BRAIN RACK", "plain", (110, 220, 255), "rack", (62, 64, 70), (
        ("strip", 52, 31, 232, 71, (14, 24, 34), "paint"), ("name", 60, 38, 224, 64), ("lamp", 252, 42, GREEN), ("lamp", 252, 60, RED), ("knobs", 288, 330, 51, 2, 27, "silver"),
        ("strip", 48, 76, 349, 78, (24, 24, 26), "paint"), ("jack", 60, 95), ("knobs", 88, 334, 95, 9, 18, "silver")), "hammered", (12, 23, 385, 113)),
}
