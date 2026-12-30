"""Amplifier heads. Each is a combination of shell, grille, panel and knobs"""
from dataclasses import dataclass

from PIL import Image, ImageDraw

import bass_heads
import flip_top
import guitar_heads
import layouts
import parts
import small_box
from parts import S

SIZE = (397, 133)
BLACK, GOLD, SILVER = (38, 38, 40), (212, 170, 96), (196, 198, 202)
CREAM, WHITE, BROWN = (226, 212, 176), (226, 226, 222), (98, 62, 38)


@dataclass(frozen=True)
class Amp:
    name: str
    letters: str
    shell: tuple = BLACK
    finish: str = "tolex"
    grille: str = "weave"
    cloth: tuple = (52, 50, 48)
    thread: tuple = (92, 86, 78)
    panel: tuple = GOLD
    panel_finish: str = "brushed"
    is_panel_on_top: bool = False
    panel_height: int = 34
    knobs: int = 8
    knob: str = "gold"
    piping: tuple = None
    ink: tuple = GOLD                  # color of the name
    lamp: tuple = (255, 60, 34)
    width: int = 385
    corners: bool = True
    has_plate: bool = False            # the name is on a black plate
    shape: str = ""                    # one of SHAPES, for amps that are not a usual head


AMPS = {
    "jcm": Amp("Marshmallow", "script", ink=WHITE, piping=(208, 176, 110)),
    "slvrface": guitar_heads.COMBOS["slvrface"],
    "tnxablk": Amp("Tone Launcher X1", "plain", grille="perforated", cloth=(66, 66, 70), panel=(34, 34, 37), panel_finish="paint", knob="silver", knobs=6, ink=SILVER, lamp=(90, 255, 120), width=330),
    "5150": Amp("PEA WAVE", "tall", grille="perforated", cloth=(56, 56, 60), panel=SILVER, knob="black", knobs=10, ink=SILVER),
    "ampgchrm": bass_heads.HEADS["ampgchrm"],
    "fndrtwdg": guitar_heads.COMBOS["fndrtwdg"],
    "fndrhtrd": guitar_heads.COMBOS["fndrhtrd"],
    "msbogdul": guitar_heads.HEADS["msbogdul"],
    "elgntblu": Amp("Boutique Blue", "hand", ink=(34, 46, 84), shell=(34, 46, 84), cloth=(168, 146, 104), thread=(112, 88, 54), panel=(206, 170, 116), knob="black", knobs=9, piping=(214, 200, 168)),
    "mdnwhplx": Amp("Marshmallow White", "script", ink=SILVER, shell=WHITE, grille="tubes", cloth=(20, 34, 46), thread=(70, 220, 210), panel=(232, 232, 230), panel_finish="paint", knob="silver", knobs=8, lamp=(60, 220, 210), has_plate=True),
    "roljazz": guitar_heads.COMBOS["roljazz"],
    "orngr120": Amp("TANGERINE", "slab", shell=(224, 106, 30), cloth=(206, 186, 142), thread=(178, 154, 108), panel=(240, 234, 216), panel_finish="paint", knob="black", knobs=6, piping=(240, 234, 220), ink=(52, 32, 20), width=320),
    "mdnbkplx": Amp("Marshmallow Black", "script", ink=(120, 240, 160), shell=(24, 26, 28), grille="tubes", cloth=(12, 34, 24), thread=(90, 240, 140), panel=(24, 26, 28), panel_finish="paint", knob="silver", knobs=8, lamp=(90, 240, 140), has_plate=True),
    "fndrtwin": guitar_heads.COMBOS["fndrtwin"],
    "ba500": Amp("BASS", "wide", shell=(58, 58, 62), finish="hammered", grille="perforated", cloth=(84, 86, 92), panel=(48, 48, 52), panel_finish="hammered", is_panel_on_top=True, knob="silver", knobs=6, ink=SILVER, lamp=(80, 160, 255), width=330),
    "msamkwd": guitar_heads.HEADS["msamkwd"],
    "mesamkv": guitar_heads.HEADS["mesamkv"],
    "jtm": Amp("Marshmallow 45", "script", ink=(250, 238, 206), shell=(40, 34, 32), cloth=(150, 124, 84), thread=(92, 62, 40), panel=(206, 166, 84), knob="gold", knobs=7, piping=(222, 200, 150)),
    "jbdumble": Amp("Dumbbell", "script", shell=(132, 82, 46), grille="diamonds", cloth=(26, 26, 28), thread=(112, 112, 108), panel=(206, 206, 202), is_panel_on_top=True, knob="black", knobs=7, piping=(222, 210, 180), ink=(240, 232, 208), lamp=(255, 60, 40), width=345),
    "jetcity": Amp("Jet Village", "script", shell=(28, 28, 30), cloth=(30, 38, 70), thread=(44, 56, 98), panel=(24, 24, 27), panel_finish="paint", knob="black", knobs=9, piping=(226, 228, 232), ink=WHITE, lamp=(90, 160, 255)),
    "ac30": guitar_heads.COMBOS["ac30"],
    "evh": Amp("EV Heavy", "tall", shell=(226, 220, 200), grille="perforated", cloth=(44, 44, 46), panel=(214, 214, 212), knob="black", knobs=7, ink=(236, 230, 210), width=340),
    "tnxared": Amp("Tone Launcher X1", "wide", shell=(172, 30, 32), grille="perforated", cloth=(52, 50, 52), panel=(28, 28, 30), panel_finish="paint", knob="silver", knobs=6, ink=(230, 80, 70), lamp=(255, 200, 90), width=330),
    "friedman": Amp("FRIED HAM", "slab", shell=(30, 29, 29), cloth=(34, 33, 33), thread=(52, 50, 48), panel=(204, 160, 84), knob="black", knobs=9, piping=(204, 160, 84), ink=(222, 182, 104), panel_height=30),
    "supro": guitar_heads.COMBOS["supro"],
    "diezel": guitar_heads.HEADS["diezel"],
    "whtmdrn": Amp("MODERN GAIN", "plain", shell=(28, 28, 30), grille="perforated", cloth=(112, 22, 26), panel=(24, 24, 26), panel_finish="paint", knob="black", knobs=10, ink=(244, 244, 244), lamp=(255, 50, 40)),
    "woodamp": Amp("Natural Wood", "slab", shell=(188, 138, 74), finish="wood", grille="slats", cloth=(202, 152, 86), panel=(232, 224, 204), panel_finish="paint", knob="black", knobs=9, corners=False),
}


# added later, so they come after the pedals and the numbers of the others stay. The EEZ Studio projects don't have them
MORE_AMPS = {
    **{name: head for name, head in bass_heads.HEADS.items() if name != "ampgchrm"},
    "ampgb15": Amp("Amp Egg B", "script", shell=(38, 42, 52), cloth=(62, 68, 80), thread=(120, 130, 142), panel=(204, 207, 212), knob="black", knobs=5, ink=(246, 246, 250), lamp=(255, 60, 40), width=300, shape="flip top"),
    "orngbass": Amp("TANGERINE BASS", "slab", shell=(224, 106, 30), grille="metal", cloth=(238, 236, 228), panel=(240, 156, 48), panel_finish="paint", knob="black", knobs=5, ink=(30, 24, 20), width=350),
    "fndrbass": Amp("Bender Bass", "script", cloth=(150, 132, 96), thread=(104, 88, 60), panel=(26, 26, 28), panel_finish="paint", is_panel_on_top=True, knob="black", knobs=7, piping=(198, 200, 204), ink=(28, 26, 26), lamp=(255, 60, 40), width=370),
    "sunn": Amp("SUNNY", "plain", shell=(28, 28, 30), grille="ribbed", cloth=(44, 44, 47), thread=(26, 26, 28), panel=(206, 208, 212), knob="black", knobs=8, piping=(200, 202, 206), ink=(244, 244, 244), lamp=(255, 60, 40)),
    "jubilee": Amp("Marshmallow Silver", "script", shell=SILVER, cloth=(38, 36, 40), thread=(100, 96, 95), panel=SILVER, knob="silver", knobs=8, piping=WHITE, ink=WHITE),
    "dumble": Amp("Dumbbell Drive", "script", shell=(42, 38, 36), grille="diamonds", cloth=(96, 80, 54), thread=(188, 165, 124), panel=(36, 32, 30), panel_finish="paint", is_panel_on_top=True, knob="cream", knobs=9, ink=CREAM, piping=CREAM, has_plate=True),
    "mezza": Amp("MEZZO BARBER", "plain", shell=(25, 24, 26), grille="honeycomb", cloth=(26, 24, 26), thread=(172, 22, 24), panel=(26, 26, 28), panel_finish="paint", knob="black", knobs=11, ink=WHITE, lamp=(255, 60, 40), has_plate=True),
    "marsred": Amp("Marshmallow Red", "script", shell=(160, 22, 26), cloth=(36, 32, 28), thread=(86, 68, 58), panel=GOLD, knobs=7, ink=CREAM, piping=GOLD),
    "bass53": guitar_heads.COMBOS["bass53"],
    "powerbal": Amp("ANGLE POWER", "wide", grille="tubes", cloth=(42, 7, 9), thread=(242, 42, 14), panel=(40, 40, 44), knobs=12, knob="silver", ink=SILVER, panel_height=40, has_plate=True),
    "tweedsm": guitar_heads.COMBOS["tweedsm"],
    "jbdmb2": Amp("Dumbbell II", "script", shell=(45, 66, 86), grille="slats", cloth=(116, 78, 46), panel=(206, 188, 148), knob="black", knobs=9, ink=WHITE, is_panel_on_top=True, piping=GOLD, lamp=(70, 180, 248)),
    "jbdmb3": Amp("Dumbbell III", "script", shell=(226, 213, 182), grille="perforated", cloth=(58, 50, 40), panel=(46, 48, 50), knob="cream", knobs=8, ink=CREAM, is_panel_on_top=True, lamp=(60, 216, 110), width=358),
    "jbtwin": guitar_heads.COMBOS["jbtwin"],
    "ac30cu": guitar_heads.COMBOS["ac30cu"],
    "jbmk4": Amp("Marshmallow IV", "script", shell=(46, 62, 44), grille="weave", cloth=(176, 152, 112), thread=(74, 60, 40), panel=GOLD, knob="gold", knobs=6, ink=CREAM, piping=CREAM, has_plate=True),
    "milkman": guitar_heads.COMBOS["milkman"],
    "acoustic": Amp("Resonance", "wide", grille="perforated", panel=(58, 148, 192), knob="black", knobs=5, ink=(98, 207, 252), piping=SILVER, lamp=(100, 200, 255)),
    "bogner": Amp("Bognero", "script", shell=(30, 29, 30), cloth=(146, 116, 78), thread=(74, 56, 38), panel=(22, 22, 24), panel_finish="paint", knob="cream", knobs=10, piping=(222, 200, 150), ink=(246, 230, 186)),
    "victory": guitar_heads.HEADS["victory"],
    "engl": guitar_heads.HEADS["engl"],
    "hiwatt": guitar_heads.HEADS["hiwatt"],
    "laney": Amp("Lion Lane", "serif", shell=(26, 26, 28), cloth=(56, 58, 62), thread=(84, 86, 92), panel=(206, 208, 212), knob="black", knobs=8, piping=(220, 222, 226), ink=(246, 246, 244), lamp=(255, 80, 40), has_plate=True),
    "randall": Amp("Randalf", "brush", shell=(28, 28, 30), cloth=(44, 44, 48), thread=(66, 66, 72), panel=SILVER, knob="black", knobs=9, piping=(196, 198, 202), ink=(236, 238, 242), lamp=(255, 40, 30)),
    "revv": Amp("REVUE 120", "wide", shell=(26, 26, 28), cloth=(34, 34, 37), thread=(50, 50, 55), panel=(24, 24, 27), panel_finish="paint", knob="silver", knobs=11, ink=(232, 232, 236), lamp=(180, 90, 255), has_plate=True),
    "prs": Amp("PR Songbird", "hand", shell=(28, 28, 30), cloth=(58, 58, 62), thread=(88, 88, 94), panel=(22, 22, 24), panel_finish="paint", is_panel_on_top=True, knob="black", knobs=9, piping=(150, 152, 158), ink=(232, 234, 238)),
    "lonestar": guitar_heads.COMBOS["lonestar"],
    "hughes": Amp("BLUE KETTLE", "plain", shell=(30, 32, 38), grille="tubes", cloth=(10, 22, 56), thread=(70, 140, 255), panel=(196, 198, 204), knob="black", knobs=9, ink=(170, 205, 255), lamp=(70, 140, 255)),
    "soldano": Amp("SOLDIER", "plain", shell=(26, 26, 27), grille="perforated", cloth=(44, 44, 47), panel=SILVER, knob="black", knobs=10, piping=(150, 152, 156), ink=(226, 228, 232)),
    "blkstar": Amp("DARK STAR", "wide", shell=(22, 22, 24), cloth=(34, 34, 37), thread=(62, 64, 70), panel=(24, 24, 26), panel_finish="paint", knob="silver", knobs=10, piping=(150, 154, 162), ink=(240, 240, 240), lamp=(120, 210, 255)),
    "matchlss": guitar_heads.COMBOS["matchlss"],
    "tworock": Amp("Two Stones", "script", shell=(28, 28, 30), cloth=(42, 42, 45), thread=(62, 62, 67), panel=(200, 202, 208), is_panel_on_top=True, knob="black", knobs=9, piping=(196, 198, 202), ink=(234, 236, 240), lamp=(255, 60, 40), width=365),
    "darkglas": Amp("DIM GLASS", "plain", shell=(176, 178, 182), panel=(200, 202, 206), knob="black", ink=(28, 28, 30), lamp=(90, 160, 255), width=360, shape="small box"),
    "redseven": guitar_heads.HEADS["redseven"],
    "drz": guitar_heads.HEADS["drz"],
    "egnater": guitar_heads.HEADS["egnater"],
}


def draw_name(image, amp, grille):
    middle = (grille[1] + grille[3]) / 2
    if amp.has_plate or amp.grille in ("tubes", "slats"):
        # a small one leaves the tubes visible
        half, tall = (76, 16) if amp.has_plate or amp.grille == "slats" else (62, 12.5)
        plate = (SIZE[0] / 2 - half, middle - tall, SIZE[0] / 2 + half, middle + tall)
        parts.shadow(image, plate, 2)
        parts.place(image, lambda size: parts.paint(size, (24, 24, 26)), plate, 2)
        parts.edge(image, plate, 2, 150, 120)
        box = (plate[0] + 9, plate[1] + 5, plate[2] - 9, plate[3] - 5)
    else:
        box = (SIZE[0] / 2 - 88, middle - 14, SIZE[0] / 2 + 88, middle + 14)
    parts.lettering(image, amp.name, amp.letters, box, amp.ink)


def draw_handle(image, middle):
    parts.shadow(image, (middle - 44, 5, middle + 44, 11), 3, (0, 2), 1.5)
    parts.place(image, lambda size: parts.tolex(size, (44, 40, 38), 12), (middle - 42, 4, middle + 42, 10.5), 3)
    parts.edge(image, (middle - 42, 4, middle + 42, 10.5), 3, 90, 120)
    for side in (-1, 1):
        box = (middle + side * 46 - 7, 4.5, middle + side * 46 + 7, 14)
        parts.place(image, lambda size: parts.brushed(size, SILVER), box, 1.5)
        parts.edge(image, box, 1.5)


def draw_panel(image, amp, box):
    left, top, right, bottom = box
    parts.place(image, lambda size: parts.FINISHES[amp.panel_finish](size, amp.panel), box, 0.8)
    parts.edge(image, box, 0.8, 120, 170, 0.9)
    is_dark = sum(amp.panel) < 330
    ink = (206, 206, 200) if is_dark else (36, 30, 24)
    middle = (top + bottom) / 2
    parts.lamp(image, left + 13, middle, 3.4, amp.lamp)
    parts.toggle(image, left + 26, middle + 1)
    parts.toggle(image, left + 36, middle + 1)
    ball_x = right - 13
    parts.ball(image, ball_x, middle, 5, (168, 168, 172))
    parts.ball(image, ball_x, middle, 2.7, (26, 26, 28))
    start, end = left + 58, right - 34
    diameter = min(amp.panel_height - 14, (end - start) / max(amp.knobs - 1, 1) - 7.5, 21)
    for index in range(amp.knobs):
        x = start + (end - start) * index / max(amp.knobs - 1, 1)
        turn = ((index * 5 + len(amp.grille)) % 7 - 3) * 0.33
        parts.put_knob(image, x, middle, diameter, amp.knob, turn, ink)


SHAPES = {"flip top": flip_top.draw, "small box": small_box.draw}


def draw(amp):
    if isinstance(amp, layouts.Head):
        return layouts.draw(amp, SIZE)
    if amp.shape:
        return SHAPES[amp.shape](amp, SIZE)
    image = Image.new("RGBA", (SIZE[0] * S, SIZE[1] * S), (0, 0, 0, 0))
    left = (SIZE[0] - amp.width) / 2
    right = left + amp.width
    body = (left, 12, right, 126)
    parts.shadow(image, body, 4, (0, 2.5), 1.6, 190)
    draw_handle(image, SIZE[0] / 2)
    parts.place(image, lambda size: parts.FINISHES[amp.finish](size, amp.shell), body, 4)
    parts.edge(image, body, 4, 120, 190, 1.6)

    inner = (left + 11, 22, right - 11, 116)
    split = inner[1] + amp.panel_height if amp.is_panel_on_top else inner[3] - amp.panel_height
    grille = (inner[0], split + 3, inner[2], inner[3]) if amp.is_panel_on_top else (inner[0], inner[1], inner[2], split - 3)
    panel = (inner[0], inner[1], inner[2], split) if amp.is_panel_on_top else (inner[0], split, inner[2], inner[3])

    parts.place(image, lambda size: parts.GRILLES[amp.grille](size, amp.cloth, amp.thread), grille, 1)
    shade = Image.new("RGBA", image.size, (0, 0, 0, 0))
    ImageDraw.Draw(shade).rectangle(parts.scaled((grille[0], grille[1], grille[2], grille[1] + 5)), fill=(0, 0, 0, 120))
    parts.place(image, lambda size: shade.crop((int(round(grille[0] * S)), int(round(grille[1] * S)), int(round(grille[0] * S)) + size[0], int(round(grille[1] * S)) + size[1])), grille)
    parts.edge(image, grille, 1, 70, 210, 1.4, is_raised=False)
    if amp.piping:
        ImageDraw.Draw(image).rounded_rectangle(parts.scaled((grille[0] - 1, grille[1] - 1, grille[2] + 1, grille[3] + 1)), S, outline=(*amp.piping, 255), width=int(1.4 * S))
    draw_panel(image, amp, panel)
    draw_name(image, amp, grille)
    if amp.corners:
        for x in (left, right - 12):
            for y in (12, 114):
                parts.place(image, lambda size: parts.brushed(size, (150, 150, 154)), (x, y, x + 12, y + 12), 3)
                parts.edge(image, (x, y, x + 12, y + 12), 3, 130, 160)
                parts.screw(image, x + 6, y + 6)
    for x in (left + 30, right - 46):
        parts.place(image, lambda size: parts.paint(size, (24, 24, 25)), (x, 125.5, x + 16, 129.5), 1)
    return image.resize(SIZE, Image.LANCZOS)
