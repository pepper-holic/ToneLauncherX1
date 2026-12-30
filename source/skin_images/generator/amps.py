"""Amplifier heads. Each is a combination of shell, grille, panel and knobs"""
from dataclasses import dataclass

from PIL import Image, ImageDraw

import parts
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


AMPS = {
    "jcm": Amp("Marshmallow", "script", ink=WHITE, piping=(208, 176, 110)),
    "slvrface": Amp("Bender Silver", "script", grille="ribbed", cloth=(120, 128, 134), thread=(70, 116, 150), panel=SILVER, is_panel_on_top=True, knob="black", knobs=9, ink=WHITE, lamp=(255, 70, 50)),
    "tnxablk": Amp("Tone Launcher X1", "plain", grille="perforated", cloth=(66, 66, 70), panel=(34, 34, 37), panel_finish="paint", knob="silver", knobs=6, ink=SILVER, lamp=(90, 255, 120), width=330),
    "5150": Amp("PEA WAVE", "tall", grille="perforated", cloth=(56, 56, 60), panel=SILVER, knob="black", knobs=10, ink=SILVER),
    "ampgchrm": Amp("Amp Egg", "script", shell=(34, 34, 36), grille="diamonds", cloth=(30, 31, 34), thread=(96, 98, 104), panel=(208, 210, 214), is_panel_on_top=True, knob="black", knobs=7, piping=(196, 198, 202), ink=(230, 232, 236), lamp=(255, 60, 40), width=360),
    "fndrtwdg": Amp("Bender Tweed", "script", shell=(206, 164, 92), finish="wood", cloth=(98, 62, 40), thread=(150, 104, 62), panel=(176, 178, 180), is_panel_on_top=True, knob="cream", knobs=6, ink=(236, 206, 150), corners=False),
    "fndrhtrd": Amp("Bender Hot", "script", shell=(44, 42, 42), grille="ribbed", cloth=(96, 90, 82), thread=(54, 50, 46), panel=(206, 206, 204), is_panel_on_top=True, knob="cream", knobs=5, ink=WHITE, width=350),
    "msbogdul": Amp("MESSY DUAL", "wide", grille="diamonds", cloth=(136, 138, 142), thread=(206, 208, 212), panel=(30, 30, 33), panel_finish="paint", knob="silver", knobs=10, ink=(30, 30, 33)),
    "elgntblu": Amp("Boutique Blue", "hand", ink=(34, 46, 84), shell=(34, 46, 84), cloth=(168, 146, 104), thread=(112, 88, 54), panel=(206, 170, 116), knob="black", knobs=9, piping=(214, 200, 168)),
    "mdnwhplx": Amp("Marshmallow White", "script", ink=SILVER, shell=WHITE, grille="tubes", cloth=(20, 34, 46), thread=(70, 220, 210), panel=(232, 232, 230), panel_finish="paint", knob="silver", knobs=8, lamp=(60, 220, 210), has_plate=True),
    "roljazz": Amp("ROLLING JAZZ", "plain", shell=(34, 34, 36), cloth=(40, 40, 43), thread=(66, 66, 71), panel=(20, 20, 22), panel_finish="paint", is_panel_on_top=True, knob="silver", knobs=11, piping=(150, 152, 158), ink=(226, 228, 232)),
    "orngr120": Amp("TANGERINE", "slab", shell=(224, 106, 30), cloth=(206, 186, 142), thread=(178, 154, 108), panel=(240, 234, 216), panel_finish="paint", knob="black", knobs=6, piping=(240, 234, 220), ink=(52, 32, 20), width=320),
    "mdnbkplx": Amp("Marshmallow Black", "script", ink=(120, 240, 160), shell=(24, 26, 28), grille="tubes", cloth=(12, 34, 24), thread=(90, 240, 140), panel=(24, 26, 28), panel_finish="paint", knob="silver", knobs=8, lamp=(90, 240, 140), has_plate=True),
    "fndrtwin": Amp("Bender Twin", "script", grille="ribbed", cloth=(112, 108, 100), thread=(68, 64, 58), panel=(26, 26, 28), panel_finish="paint", is_panel_on_top=True, knob="black", knobs=9, ink=(236, 238, 242), lamp=(255, 60, 40)),
    "ba500": Amp("BASS", "wide", shell=(58, 58, 62), finish="hammered", grille="perforated", cloth=(84, 86, 92), panel=(48, 48, 52), panel_finish="hammered", is_panel_on_top=True, knob="silver", knobs=6, ink=SILVER, lamp=(80, 160, 255), width=330),
    "msamkwd": Amp("Messy Two", "serif", ink=(84, 40, 18), shell=(146, 78, 38), finish="wood", cloth=(178, 150, 106), thread=(120, 90, 54), panel=(28, 26, 26), panel_finish="paint", is_panel_on_top=True, knob="silver", knobs=9, corners=False),
    "mesamkv": Amp("MESSY MARK", "plain", shell=(30, 30, 32), grille="perforated", cloth=(46, 46, 50), panel=(20, 20, 22), panel_finish="paint", is_panel_on_top=True, knob="silver", knobs=11, ink=(236, 236, 236), lamp=(255, 60, 40), has_plate=True),
    "jtm": Amp("Marshmallow 45", "script", ink=(250, 238, 206), shell=(40, 34, 32), cloth=(150, 124, 84), thread=(92, 62, 40), panel=(206, 166, 84), knob="gold", knobs=7, piping=(222, 200, 150)),
    "jbdumble": Amp("Dumbbell", "script", shell=(132, 82, 46), grille="diamonds", cloth=(26, 26, 28), thread=(112, 112, 108), panel=(206, 206, 202), is_panel_on_top=True, knob="black", knobs=7, piping=(222, 210, 180), ink=(240, 232, 208), lamp=(255, 60, 40), width=345),
    "jetcity": Amp("Jet Village", "script", shell=(30, 48, 92), cloth=(30, 44, 80), thread=(58, 86, 140), panel=(24, 24, 27), panel_finish="paint", knob="silver", knobs=9, piping=(214, 216, 220), ink=SILVER, lamp=(90, 160, 255)),
    "ac30": Amp("Fox", "slab", shell=(30, 28, 28), grille="diamonds", cloth=(74, 36, 30), thread=(158, 116, 76), panel=(126, 34, 36), panel_finish="paint", is_panel_on_top=True, knob="black", knobs=8, piping=(214, 180, 110), ink=(240, 208, 134), width=340),
    "evh": Amp("EV Heavy", "tall", shell=(226, 220, 200), grille="perforated", cloth=(44, 44, 46), panel=(214, 214, 212), knob="black", knobs=7, ink=(236, 230, 210), width=340),
    "tnxared": Amp("Tone Launcher X1", "wide", shell=(172, 30, 32), grille="perforated", cloth=(52, 50, 52), panel=(28, 28, 30), panel_finish="paint", knob="silver", knobs=6, ink=(230, 80, 70), lamp=(255, 200, 90), width=330),
    "friedman": Amp("FRIED HAM", "slab", shell=(30, 29, 29), cloth=(34, 33, 33), thread=(52, 50, 48), panel=(204, 160, 84), knob="black", knobs=9, piping=(204, 160, 84), ink=(222, 182, 104), panel_height=30),
    "supro": Amp("Super Soup", "script", shell=(46, 62, 92), cloth=(176, 180, 184), thread=(126, 130, 138), panel=(60, 160, 178), panel_finish="paint", is_panel_on_top=True, knob="black", knobs=5, ink=(28, 36, 54), width=310, corners=False),
    "diezel": Amp("Diesel Fuel", "brush", shell=(28, 28, 30), grille="perforated", cloth=(38, 38, 42), panel=(196, 198, 202), knob="black", knobs=11, ink=(236, 238, 242), lamp=(90, 160, 255), panel_height=38),
    "whtmdrn": Amp("MODERN GAIN", "plain", shell=(28, 28, 30), grille="perforated", cloth=(112, 22, 26), panel=(24, 24, 26), panel_finish="paint", knob="black", knobs=10, ink=(244, 244, 244), lamp=(255, 50, 40)),
    "woodamp": Amp("Natural Wood", "slab", shell=(188, 138, 74), finish="wood", grille="slats", cloth=(202, 152, 86), panel=(232, 224, 204), panel_finish="paint", knob="black", knobs=9, corners=False),
}


# added later, so they come after the pedals and the numbers of the others stay. The EEZ Studio projects don't have them
MORE_AMPS = {
    "jubilee": Amp("Marshmallow Silver", "script", shell=SILVER, cloth=(38, 36, 40), thread=(100, 96, 95), panel=SILVER, knob="silver", knobs=8, piping=WHITE, ink=WHITE),
    "dumble": Amp("Dumbbell Drive", "script", shell=(42, 38, 36), grille="diamonds", cloth=(96, 80, 54), thread=(188, 165, 124), panel=(36, 32, 30), panel_finish="paint", is_panel_on_top=True, knob="cream", knobs=9, ink=CREAM, piping=CREAM, has_plate=True),
    "mezza": Amp("MEZZO BARBER", "plain", shell=(25, 22, 24), grille="metal", cloth=(42, 37, 34), panel=(168, 42, 26), knob="black", knobs=11, ink=WHITE, lamp=(255, 170, 30), piping=(218, 66, 32), has_plate=True),
    "marsred": Amp("Marshmallow Red", "script", shell=(160, 22, 26), cloth=(36, 32, 28), thread=(86, 68, 58), panel=GOLD, knobs=7, ink=CREAM, piping=GOLD),
    "bass53": Amp("Bender 53", "script", shell=(194, 141, 64), finish="wood", cloth=(108, 76, 50), thread=(176, 128, 74), panel=(92, 62, 34), is_panel_on_top=True, knob="cream", knobs=5, ink=CREAM, corners=False, width=348),
    "powerbal": Amp("ANGLE POWER", "wide", grille="tubes", cloth=(42, 7, 9), thread=(242, 42, 14), panel=(40, 40, 44), knobs=12, knob="silver", ink=SILVER, panel_height=40, has_plate=True),
    "tweedsm": Amp("Bender Mini", "script", shell=(222, 168, 80), finish="wood", grille="ribbed", cloth=(150, 106, 62), thread=(230, 188, 120), panel=(182, 168, 148), knob="black", knobs=3, ink=(255, 244, 214), width=275, corners=False),
    "jbdmb2": Amp("Dumbbell II", "script", shell=(45, 66, 86), grille="slats", cloth=(116, 78, 46), panel=(206, 188, 148), knob="black", knobs=9, ink=WHITE, is_panel_on_top=True, piping=GOLD, lamp=(70, 180, 248)),
    "jbdmb3": Amp("Dumbbell III", "script", shell=(226, 213, 182), grille="perforated", cloth=(58, 50, 40), panel=(46, 48, 50), knob="cream", knobs=8, ink=CREAM, is_panel_on_top=True, lamp=(60, 216, 110), width=358),
    "jbtwin": Amp("Bender Coast", "script", shell=(112, 44, 36), grille="ribbed", cloth=(176, 162, 136), thread=(94, 72, 56), panel=(64, 38, 27), knob="cream", knobs=10, ink=CREAM, is_panel_on_top=True, piping=CREAM, has_plate=True),
    "ac30cu": Amp("Fox Copper", "slab", shell=(104, 54, 36), grille="diamonds", cloth=(54, 35, 24), thread=(212, 144, 88), panel=(209, 128, 76), knob="black", knobs=7, ink=GOLD, piping=(240, 174, 94), has_plate=True),
    "jbmk4": Amp("Marshmallow IV", "script", shell=(46, 62, 44), grille="weave", cloth=(176, 152, 112), thread=(74, 60, 40), panel=GOLD, knob="gold", knobs=6, ink=CREAM, piping=CREAM, has_plate=True),
    "milkman": Amp("Creamery", "serif", shell=CREAM, cloth=(170, 137, 102), thread=(92, 67, 40), panel=(76, 46, 32), panel_finish="paint", knob="cream", knobs=6, ink=CREAM, is_panel_on_top=True, width=342, piping=BROWN),
    "acoustic": Amp("Resonance", "wide", grille="perforated", panel=(58, 148, 192), knob="black", knobs=5, ink=(98, 207, 252), piping=SILVER, lamp=(100, 200, 255)),
    "trace": Amp("Green Line", "wide", shell=(32, 40, 35), grille="metal", cloth=(46, 58, 48), panel=(26, 32, 30), panel_finish="paint", knob="silver", knobs=11, ink=(148, 239, 90), lamp=(104, 255, 60), piping=(80, 184, 60), corners=False),
    "bogner": Amp("Bognero", "script", shell=(30, 29, 30), cloth=(146, 116, 78), thread=(74, 56, 38), panel=(22, 22, 24), panel_finish="paint", knob="cream", knobs=10, piping=(222, 200, 150), ink=(246, 230, 186)),
    "victory": Amp("Victorious", "serif", shell=(48, 52, 58), grille="perforated", cloth=(58, 62, 68), panel=(20, 21, 23), panel_finish="paint", knob="black", knobs=8, ink=(236, 216, 156), lamp=(255, 170, 60), width=330),
    "engl": Amp("ANGLE", "wide", shell=(26, 26, 28), grille="perforated", cloth=(44, 44, 48), panel=(48, 50, 54), knob="black", knobs=11, ink=(226, 228, 232), lamp=(255, 60, 40), panel_height=38),
    "hiwatt": Amp("HIGH WATTAGE", "wide", shell=(22, 22, 24), cloth=(62, 64, 70), thread=(34, 35, 39), panel=(18, 18, 20), panel_finish="paint", knob="black", knobs=7, piping=(236, 236, 232), ink=(244, 244, 240), has_plate=True),
    "laney": Amp("Lion Lane", "serif", shell=(26, 26, 28), cloth=(56, 58, 62), thread=(84, 86, 92), panel=(206, 208, 212), knob="black", knobs=8, piping=(220, 222, 226), ink=(246, 246, 244), lamp=(255, 80, 40), has_plate=True),
    "randall": Amp("Randalf", "brush", shell=(28, 28, 30), cloth=(44, 44, 48), thread=(66, 66, 72), panel=SILVER, knob="black", knobs=9, piping=(196, 198, 202), ink=(236, 238, 242), lamp=(255, 40, 30)),
    "revv": Amp("REVUE 120", "wide", shell=(26, 26, 28), cloth=(26, 12, 44), thread=(180, 90, 255), panel=(24, 24, 27), panel_finish="paint", knob="silver", knobs=11, ink=(214, 170, 255), lamp=(180, 90, 255), has_plate=False, grille="tubes"),
    "prs": Amp("PR Songbird", "hand", shell=(28, 28, 30), cloth=(58, 58, 62), thread=(88, 88, 94), panel=(22, 22, 24), panel_finish="paint", is_panel_on_top=True, knob="black", knobs=9, piping=(150, 152, 158), ink=(232, 234, 238)),
    "lonestar": Amp("Messy Star", "serif", shell=(36, 34, 34), cloth=(166, 140, 98), thread=(96, 70, 42), panel=(32, 30, 30), panel_finish="paint", is_panel_on_top=True, knob="cream", knobs=9, piping=(210, 186, 140), ink=(70, 34, 18)),
    "hughes": Amp("BLUE KETTLE", "plain", shell=(30, 32, 38), grille="tubes", cloth=(10, 22, 56), thread=(70, 140, 255), panel=(196, 198, 204), knob="black", knobs=9, ink=(170, 205, 255), lamp=(70, 140, 255)),
    "soldano": Amp("SOLDIER", "plain", shell=(26, 26, 27), grille="perforated", cloth=(44, 44, 47), panel=SILVER, knob="black", knobs=10, piping=(150, 152, 156), ink=(226, 228, 232)),
    "blkstar": Amp("DARK STAR", "wide", shell=(22, 22, 24), cloth=(34, 34, 37), thread=(62, 64, 70), panel=(24, 24, 26), panel_finish="paint", knob="silver", knobs=10, piping=(150, 154, 162), ink=(240, 240, 240), lamp=(120, 210, 255)),
    "matchlss": Amp("MATCHBOX", "slab", shell=(30, 30, 32), cloth=(48, 48, 52), thread=(72, 72, 78), panel=(20, 20, 22), panel_finish="paint", is_panel_on_top=True, knob="cream", knobs=7, piping=(226, 222, 210), ink=(246, 240, 222), lamp=(255, 200, 90), width=350, has_plate=True),
    "tworock": Amp("Two Stones", "script", shell=(28, 28, 30), cloth=(42, 42, 45), thread=(62, 62, 67), panel=(200, 202, 208), is_panel_on_top=True, knob="black", knobs=9, piping=(196, 198, 202), ink=(234, 236, 240), lamp=(255, 60, 40), width=365),
    "rack": Amp("BRAIN RACK", "plain", shell=(70, 72, 78), finish="hammered", grille="perforated", cloth=(26, 27, 30), panel=(18, 22, 30), panel_finish="paint", knob="silver", knobs=8, ink=(110, 220, 255), lamp=(90, 255, 120), panel_height=42),
    "darkglas": Amp("DIM GLASS", "plain", shell=(150, 152, 156), finish="brushed", grille="metal", cloth=(178, 180, 184), panel=(166, 168, 172), knob="black", knobs=8, ink=(26, 26, 28), lamp=(120, 200, 255), width=330, corners=False),
    "aguilar": Amp("Eagle Air", "serif", shell=(30, 30, 32), grille="metal", cloth=(200, 202, 206), panel=(200, 202, 206), knob="black", knobs=9, ink=(24, 24, 26), lamp=(255, 60, 40), width=365, corners=False),
    "gallien": Amp("GALLEON CRUISER", "wide", shell=(28, 28, 30), grille="metal", cloth=(34, 34, 36), panel=(150, 152, 156), is_panel_on_top=True, knob="black", knobs=10, ink=(236, 236, 236), lamp=(255, 60, 40), width=365, corners=False),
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


def draw(amp):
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
