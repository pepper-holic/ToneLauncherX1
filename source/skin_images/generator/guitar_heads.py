"""Combos and guitar heads with an unusual front, see layouts.py"""
from layouts import BLUE, RED, WHITE, Head

TOLEX, CREAM, DARK = (36, 36, 38), (236, 218, 176), (40, 38, 34)
BROWN, AMBER = (74, 48, 34), (255, 190, 80)


def combo(name, letters, ink, front, panel, finish, cloth, knobs, style, name_box, *more, width=366, piping=None, strap=(40, 36, 34), marks=(206, 206, 200), shell="tolex", lamp=RED):
    """the controls at the top and a large cloth. finish belongs to the panel, cloth = grille, color, thread"""
    left, right = 198.5 - width / 2, 198.5 + width / 2
    field = (left + 9, 50, right - 9, 120)
    controls = [("handle", strap), ("strip", left + 9, 18, right - 9, 46, panel, finish), ("cloth", *field, *cloth)]
    if piping:
        controls.append(("outline", field[0] - 1, field[1] - 1, field[2] + 1, field[3] + 1, piping))
    controls += [("jack", left + 21, 32), ("jack", left + 35, 32), ("knobs", left + 62, right - 48, 32, knobs, 19, style), ("lamp", right - 21, 32, lamp), ("name", *name_box)]
    return Head(name, letters, ink, "case", front, (*controls, *more), shell, (left, 10, right, 128), marks)


LEFT = (42, 54, 172, 82)
TWEED = (214, 170, 96)
COMBOS = {
    "fndrtwin": combo("Bender Twin", "script", (240, 242, 246), TOLEX, (26, 26, 28), "paint", ("ribbed", (128, 126, 120), (84, 82, 78)), 9, "black", LEFT, piping=(196, 198, 202), width=378),
    "slvrface": combo("Bender Silver", "script", (244, 246, 250), TOLEX, (204, 208, 214), "brushed", ("ribbed", (128, 138, 146), (72, 122, 160)), 9, "black", LEFT, piping=(214, 216, 220), width=378, marks=(40, 90, 140)),
    "jbtwin": combo("Bender Coast", "script", CREAM, (226, 182, 98), (74, 46, 34), "paint", ("weave", (84, 48, 38), (142, 98, 66)), 8, "black", LEFT, width=378, shell="tweed", strap=BROWN),
    "fndrhtrd": combo("Bender Hot", "script", (24, 24, 28), TOLEX, (206, 206, 204), "brushed", ("weave", (158, 160, 164), (104, 106, 112)), 7, "black", (56, 54, 176, 82), width=330, marks=DARK),
    "fndrtwdg": combo("Bender Tweed", "script", (240, 212, 156), TWEED, (190, 192, 194), "brushed", ("weave", (98, 58, 40), (150, 104, 62)), 6, "cream", (118, 70, 279, 102), width=360, shell="tweed", strap=BROWN, marks=DARK),
    "tweedsm": combo("Bender Mini", "script", (255, 236, 190), TWEED, (190, 188, 184), "brushed", ("weave", (98, 58, 40), (146, 98, 62)), 3, "black", (126, 70, 271, 102), width=232, shell="tweed", strap=BROWN, marks=DARK),
    "bass53": combo("Bender 53", "script", CREAM, (200, 152, 78), (92, 62, 34), "brushed", ("weave", (108, 76, 50), (176, 128, 74)), 5, "cream", (118, 70, 279, 102), width=310, shell="tweed", strap=BROWN),
    "milkman": combo("Creamery", "serif", (246, 236, 206), (226, 212, 176), (76, 46, 32), "paint", ("weave", (150, 112, 78), (92, 67, 40)), 6, "cream", (62, 54, 172, 80), width=322, piping=(98, 62, 38), strap=BROWN),
    "roljazz": combo("ROLLING JAZZ", "plain", (232, 234, 238), (34, 34, 36), (20, 20, 22), "paint", ("weave", (44, 44, 47), (72, 72, 77)), 11, "silver", (40, 92, 178, 112), width=382, piping=(150, 152, 158)),
    "ac30": combo("Fox", "slab", (246, 214, 140), (30, 28, 28), (132, 34, 36), "paint", ("diamonds", (84, 44, 34), (168, 122, 80)), 8, "black", (156, 68, 241, 102), ("strip", 25, 52, 372, 54, (222, 188, 112)), width=372, piping=(214, 180, 110)),
    "ac30cu": combo("Fox Copper", "slab", (246, 214, 140), (30, 28, 28), (209, 128, 76), "brushed", ("diamonds", (84, 46, 32), (172, 118, 78)), 8, "black", (122, 70, 275, 100), ("strip", 25, 52, 372, 54, (222, 188, 112)), width=372, piping=(214, 180, 110), marks=DARK),
    "supro": combo("Super Soup", "script", (28, 36, 54), (46, 62, 92), (60, 160, 178), "paint", ("weave", (176, 180, 184), (126, 130, 138)), 5, "black", (126, 56, 271, 84), ("strip", 58, 104, 339, 108, (240, 240, 236)), width=300, marks=DARK),
    "matchlss": combo("MATCHBOX", "slab", (255, 240, 200), (30, 30, 32), (20, 20, 22), "paint", ("weave", (52, 52, 56), (78, 78, 84)), 7, "cream", (132, 72, 265, 98), ("lamp", 114, 85, AMBER), ("lamp", 283, 85, AMBER), width=356, piping=(226, 222, 210), lamp=AMBER),
    "lonestar": combo("Messy Star", "serif", (250, 236, 200), (36, 34, 34), (32, 30, 30), "paint", ("weave", (166, 140, 98), (96, 70, 42)), 9, "cream", (120, 70, 277, 102), width=368, piping=(210, 186, 140)),
}

BIG = (6, 8, 391, 126)
HEADS = {
    "msbogdul": Head("MESSY DUAL", "wide", (240, 240, 242), "case", (28, 28, 30), (
        ("handle", (36, 34, 33)), ("cloth", 18, 20, 379, 114, "diamonds", (122, 124, 130), (214, 216, 220)), ("badge", 130, 26, 267, 56),
        ("strip", 34, 66, 363, 106, (24, 24, 26), "paint"), ("jack", 48, 86), ("knobs", 72, 298, 86, 10, 19, "silver"), ("toggle", 318, 88), ("toggle", 332, 88), ("lamp", 350, 86, RED)), place=(6, 10, 391, 126)),
    "mesamkv": Head("MESSY MARK", "plain", (240, 240, 240), "case", (30, 30, 32), (
        ("handle", (36, 34, 33)), ("strip", 18, 20, 379, 52, (20, 20, 22), "paint"), ("jack", 32, 36), ("knobs", 56, 344, 36, 12, 17, "silver"), ("lamp", 365, 36, RED),
        ("cloth", 18, 56, 379, 115, "perforated", (48, 48, 52), (0, 0, 0)), ("badge", 40, 70, 196, 101), ("strip", 262, 61, 364, 110, (22, 22, 24), "paint"), ("eq", 278, 348, 67, 104, 5, WHITE)), place=(6, 10, 391, 126)),
    "msamkwd": Head("Messy Two", "serif", (250, 226, 180), "case", (150, 80, 40), (
        ("handle", (70, 44, 30)), ("strip", 18, 20, 379, 52, (28, 26, 26), "paint"), ("jack", 32, 36), ("knobs", 56, 344, 36, 10, 18, "silver"), ("lamp", 365, 36, RED),
        ("cloth", 18, 56, 379, 115, "weave", (178, 150, 106), (120, 90, 54)), ("strip", 40, 70, 196, 101, (60, 34, 22), "paint"), ("name", 50, 74, 186, 97), ("strip", 262, 61, 364, 110, (28, 26, 26), "paint"), ("eq", 278, 348, 67, 104, 5, AMBER)), "wood", (6, 10, 391, 126)),
    "diezel": Head("Diesel Fuel", "brush", (240, 242, 246), "case", (28, 28, 30), (
        ("cloth", 18, 18, 379, 50, "perforated", (40, 40, 44), (0, 0, 0)), ("name", 130, 20, 267, 48), ("strip", 18, 53, 379, 117, (196, 198, 202)),
        *(("knobs", left, left + 54, y, 4, 15, "black") for left in (54, 128, 202, 276) for y in (70, 98)),
        *(("strip", x, 58, x + 1.5, 112, (90, 92, 96), "paint") for x in (117, 191, 265, 338)), ("jack", 33, 85), ("rocker", 357, 72), ("lamp", 357, 98, BLUE)), place=BIG, marks=DARK),
    "hiwatt": Head("HIGH WATTAGE", "wide", (244, 244, 240), "case", (24, 24, 26), (
        ("cloth", 20, 20, 377, 72, "weave", (62, 64, 70), (34, 35, 39)), ("outline", 19, 19, 378, 73, (236, 236, 232)), ("badge", 32, 32, 196, 60),
        ("strip", 20, 78, 377, 114, (18, 18, 20), "paint"), ("outline", 19, 77, 378, 115, (236, 236, 232)), ("jack", 34, 88), ("jack", 34, 104), ("jack", 50, 88), ("jack", 50, 104), ("knobs", 88, 286, 96, 7, 22, "black"), ("rocker", 322, 96), ("rocker", 340, 96), ("lamp", 361, 96, RED)), place=BIG),
    "victory": Head("Victorious", "serif", (240, 222, 164), "box", (52, 56, 62), (
        ("handle", (30, 30, 32)), ("cloth", 74, 24, 323, 66, "perforated", (58, 62, 68), (0, 0, 0)), ("name", 116, 30, 281, 60), ("strip", 62, 74, 335, 110, (20, 21, 23), "paint"),
        ("jack", 76, 92), ("toggle", 94, 94), ("knobs", 118, 288, 92, 8, 18, "black"), ("toggle", 306, 94), ("lamp", 322, 92, AMBER)), "hammered", (52, 14, 345, 120)),
    "engl": Head("ANGLE", "wide", (230, 232, 236), "case", (26, 26, 28), (
        ("handle", (36, 34, 33)), ("cloth", 18, 20, 379, 60, "perforated", (46, 46, 50), (0, 0, 0)), ("name", 140, 27, 257, 54), ("strip", 18, 63, 379, 115, (56, 58, 63)),
        ("jack", 34, 89), ("knobs", 60, 318, 77, 11, 16, "black"), ("knobs", 60, 318, 102, 11, 16, "black"), ("rocker", 344, 89), ("lamp", 363, 89, RED)), place=(6, 10, 391, 126)),
    "redseven": Head("RED HEAVEN", "wide", (240, 240, 242), "case", (30, 30, 32), (
        ("handle", (36, 34, 33)), ("cloth", 18, 20, 379, 80, "honeycomb", (30, 30, 33), (88, 34, 24)), ("strip", 96, 32, 301, 68, (18, 18, 20), "paint"), ("outline", 96, 32, 301, 68, (120, 122, 128)),
        ("text", 108, 39, 164, 61, "RED", "wide", (226, 34, 36)), ("text", 170, 39, 289, 61, "HEAVEN", "wide", (240, 240, 242)),
        ("strip", 18, 83, 379, 115, (22, 22, 24), "paint"), ("toggle", 32, 101), ("lamp", 48, 99, RED), ("jack", 66, 99), ("knobs", 92, 196, 99, 5, 20, "black"), ("knobs", 232, 336, 99, 5, 20, "black")), place=(6, 10, 391, 126)),
    "drz": Head("DR. ZZZ", "tall", (246, 236, 206), "case", (34, 34, 36), (
        ("handle", (30, 30, 32)), ("cloth", 24, 20, 373, 80, "weave", (150, 122, 92), (84, 56, 48)), ("outline", 23, 19, 374, 81, (240, 232, 208)), ("name", 138, 28, 259, 73),
        ("strip", 24, 85, 373, 116, (22, 22, 24), "paint"), ("toggle", 40, 102), ("toggle", 56, 102), ("lamp", 74, 100, RED), ("knobs", 150, 300, 100, 6, 21, "cream"), ("jack", 330, 100), ("jack", 350, 100)), place=(14, 10, 383, 127)),
    "egnater": Head("Ignator", "script", (250, 248, 240), "case", (214, 178, 122), (
        ("handle", (30, 30, 32)), ("strip", 6, 10, 26, 126, (34, 34, 36), "tolex"), ("strip", 371, 10, 391, 126, (34, 34, 36), "tolex"), ("strip", 28, 18, 369, 54, (22, 22, 24), "paint"),
        ("cloth", 28, 57, 369, 118, "weave", (176, 160, 128), (52, 44, 38)), ("outline", 27, 56, 370, 119, (244, 240, 226)), ("jack", 42, 36),
        *(("knobs", x, x, y, 1, 11, "cream") for x in (66, 142, 156, 232) for y in (28, 44)), ("knobs", 84, 126, 36, 3, 17, "cream"), ("knobs", 174, 216, 36, 3, 17, "cream"),
        *(("strip", x, 21, x + 1, 51, (90, 90, 94), "paint") for x in (149, 242)), ("knobs", 258, 324, 36, 4, 18, "cream"), ("rocker", 348, 36), ("name", 122, 66, 275, 110)), place=(6, 10, 391, 126)),
}
