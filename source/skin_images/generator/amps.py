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


AMPS = {
    "jcm": Amp("Sheriff 800", "slab", piping=(208, 176, 110)),
    "slvrface": Amp("Bumper Silver", "serif", grille="ribbed", cloth=(120, 128, 134), thread=(70, 116, 150), panel=SILVER, is_panel_on_top=True, knob="black", knobs=9, ink=WHITE, lamp=(255, 70, 50)),
    "tnxablk": Amp("TONE BOX", "plain", grille="perforated", cloth=(66, 66, 70), panel=(34, 34, 37), panel_finish="paint", knob="silver", knobs=6, ink=SILVER, lamp=(90, 255, 120), width=330),
    "5150": Amp("PEANUT 51", "tall", grille="perforated", cloth=(56, 56, 60), panel=SILVER, knob="black", knobs=10, ink=SILVER),
    "ampgchrm": Amp("Big Egg 300", "serif", shell=(60, 62, 66), grille="diamonds", cloth=(30, 31, 34), thread=(150, 152, 158), panel=(214, 214, 214), knob="black", knobs=5, ink=SILVER, lamp=(80, 160, 255), width=340),
    "fndrtwdg": Amp("Bumper Tweed", "slab", shell=(206, 164, 92), finish="wood", cloth=(98, 62, 40), thread=(150, 104, 62), panel=(176, 178, 180), is_panel_on_top=True, knob="cream", knobs=6, ink=(236, 206, 150), corners=False),
    "fndrhtrd": Amp("Bumper Hot", "serif", shell=(44, 42, 42), grille="ribbed", cloth=(96, 90, 82), thread=(54, 50, 46), panel=(206, 206, 204), is_panel_on_top=True, knob="cream", knobs=5, ink=SILVER, width=350),
    "msbogdul": Amp("MESSY DUAL", "wide", grille="diamonds", cloth=(136, 138, 142), thread=(206, 208, 212), panel=(30, 30, 33), panel_finish="paint", knob="silver", knobs=10, ink=(30, 30, 33)),
    "elgntblu": Amp("Boutique Blue", "hand", ink=(34, 46, 84), shell=(34, 46, 84), cloth=(168, 146, 104), thread=(112, 88, 54), panel=(206, 170, 116), knob="black", knobs=9, piping=(214, 200, 168)),
    "mdnwhplx": Amp("SHERIFF", "plain", ink=SILVER, shell=WHITE, grille="tubes", cloth=(20, 34, 46), thread=(70, 220, 210), panel=(232, 232, 230), panel_finish="paint", knob="silver", knobs=8, lamp=(60, 220, 210)),
    "roljazz": Amp("ROLLING JAZZ", "plain", shell=(52, 52, 56), grille="ribbed", cloth=(150, 154, 158), thread=(104, 108, 114), panel=(28, 40, 48), panel_finish="paint", is_panel_on_top=True, knob="silver", knobs=11, ink=(24, 40, 52), lamp=(255, 60, 40)),
    "orngr120": Amp("TANGERINE 120", "slab", shell=(224, 106, 30), cloth=(58, 46, 38), thread=(120, 96, 70), panel=(236, 230, 214), panel_finish="paint", knob="black", knobs=6, piping=(240, 234, 220), ink=(240, 200, 120), width=320),
    "mdnbkplx": Amp("SHERIFF", "plain", ink=(120, 240, 160), shell=(24, 26, 28), grille="tubes", cloth=(12, 34, 24), thread=(90, 240, 140), panel=(24, 26, 28), panel_finish="paint", knob="silver", knobs=8, lamp=(90, 240, 140)),
    "fndrtwin": Amp("Bumper Twin", "serif", grille="ribbed", cloth=(112, 108, 100), thread=(68, 64, 58), panel=(26, 26, 28), panel_finish="paint", is_panel_on_top=True, knob="black", knobs=9, ink=SILVER, lamp=(255, 60, 40)),
    "ba500": Amp("BASS 500", "wide", shell=(58, 58, 62), finish="hammered", grille="perforated", cloth=(84, 86, 92), panel=(48, 48, 52), panel_finish="hammered", is_panel_on_top=True, knob="silver", knobs=6, ink=SILVER, lamp=(80, 160, 255), width=330),
    "msamkwd": Amp("Messy Two", "serif", ink=(84, 40, 18), shell=(146, 78, 38), finish="wood", cloth=(178, 150, 106), thread=(120, 90, 54), panel=(28, 26, 26), panel_finish="paint", is_panel_on_top=True, knob="silver", knobs=9, corners=False),
    "mesamkv": Amp("MESSY FIVE", "plain", shell=(30, 30, 32), grille="perforated", cloth=(46, 46, 50), panel=(20, 20, 22), panel_finish="paint", is_panel_on_top=True, knob="black", knobs=11, ink=(230, 230, 230), lamp=(90, 160, 255)),
    "jtm": Amp("Sheriff 45", "slab", ink=(250, 238, 206), shell=(40, 34, 32), cloth=(150, 124, 84), thread=(92, 62, 40), panel=(206, 166, 84), knob="gold", knobs=7, piping=(222, 200, 150)),
    "jbdumble": Amp("Barbell", "serif", shell=(168, 160, 144), finish="tolex", cloth=(126, 70, 38), grille="slats", panel=(206, 206, 202), is_panel_on_top=True, knob="silver", knobs=6, lamp=(255, 190, 80), width=345),
    "jetcity": Amp("Jet Village", "script", shell=(30, 48, 92), cloth=(30, 44, 80), thread=(58, 86, 140), panel=(24, 24, 27), panel_finish="paint", knob="silver", knobs=9, piping=(214, 216, 220), ink=SILVER, lamp=(90, 160, 255)),
    "ac30": Amp("Voice 30", "slab", shell=(62, 36, 28), grille="diamonds", cloth=(96, 60, 38), thread=(172, 128, 74), panel=(126, 34, 36), panel_finish="paint", is_panel_on_top=True, knob="cream", knobs=8, piping=(214, 180, 110), width=340),
    "evh": Amp("BROWN 50", "tall", shell=(216, 212, 200), grille="perforated", cloth=(60, 60, 62), panel=(30, 30, 32), panel_finish="paint", knob="cream", knobs=7, ink=(222, 214, 190), width=310),
    "tnxared": Amp("TONE BOX", "wide", shell=(172, 30, 32), grille="perforated", cloth=(52, 50, 52), panel=(28, 28, 30), panel_finish="paint", knob="silver", knobs=6, ink=(230, 80, 70), lamp=(255, 200, 90), width=330),
    "friedman": Amp("Frying Pan", "script", shell=(30, 29, 29), grille="ribbed", cloth=(38, 37, 37), thread=(74, 70, 62), panel=(204, 160, 84), knob="black", knobs=6, piping=(204, 160, 84), panel_height=30),
    "supro": Amp("Super Soup 64", "slab", shell=(96, 104, 114), finish="sparkle", cloth=(64, 66, 72), thread=(140, 146, 156), panel=(196, 128, 62), knob="cream", knobs=5, ink=(224, 180, 110), width=310, corners=False),
    "diezel": Amp("KEROSENE 4", "tall", shell=(28, 28, 30), grille="perforated", cloth=(38, 38, 42), panel=(150, 152, 158), knob="black", knobs=11, ink=SILVER, lamp=(90, 160, 255), panel_height=38),
    "whtmdrn": Amp("Modern White", "hand", shell=WHITE, cloth=(196, 158, 118), thread=(158, 116, 78), panel=(238, 236, 230), panel_finish="paint", knob="gold", knobs=8, ink=(92, 52, 28), piping=(190, 150, 100)),
    "woodamp": Amp("Natural Wood", "slab", shell=(188, 138, 74), finish="wood", grille="slats", cloth=(202, 152, 86), panel=(232, 224, 204), panel_finish="paint", knob="black", knobs=9, corners=False),
}


# added later, so they come after the pedals and the numbers of the others stay. The EEZ Studio projects don't have them
MORE_AMPS = {
    "bogner": Amp("Bonfire", "script", shell=(30, 29, 30), cloth=(172, 160, 136), thread=(60, 54, 46), panel=(206, 166, 90), knob="black", knobs=10, piping=(214, 180, 110), ink=(150, 24, 20), lamp=(255, 60, 40)),
    "victory": Amp("Big Octopus", "serif", shell=(24, 30, 34), grille="perforated", cloth=(26, 62, 66), panel=(20, 22, 24), panel_finish="paint", knob="cream", knobs=8, ink=(236, 226, 196), lamp=(60, 230, 200), width=330),
    "engl": Amp("ANGLE 100", "wide", shell=(26, 26, 28), grille="perforated", cloth=(44, 44, 48), panel=(120, 124, 130), is_panel_on_top=True, knob="black", knobs=11, ink=(222, 224, 228), lamp=(255, 170, 40), panel_height=38),
    "hiwatt": Amp("HIGH VOLT", "plain", shell=(22, 22, 24), cloth=(62, 60, 56), thread=(26, 24, 22), panel=(18, 18, 20), panel_finish="paint", knob="black", knobs=7, piping=(236, 236, 232), ink=(240, 240, 236), lamp=(255, 60, 40)),
    "laney": Amp("Lion Lane", "slab", shell=(30, 46, 40), cloth=(112, 104, 86), thread=(66, 60, 48), panel=(196, 198, 202), knob="black", knobs=8, piping=(196, 198, 202), ink=(244, 236, 210), lamp=(255, 80, 40), width=345),
    "randall": Amp("RAMBLE", "tall", shell=(28, 28, 30), finish="hammered", grille="perforated", cloth=(112, 20, 22), panel=(26, 26, 28), panel_finish="paint", knob="silver", knobs=9, ink=(236, 236, 236), lamp=(255, 40, 30)),
    "revv": Amp("REVUE 120", "wide", shell=(26, 24, 32), grille="tubes", cloth=(26, 16, 44), thread=(170, 90, 250), panel=(24, 24, 28), panel_finish="paint", knob="silver", knobs=11, ink=(214, 180, 255), lamp=(180, 90, 255)),
    "prs": Amp("Songbird", "script", shell=(92, 40, 24), finish="wood", cloth=(44, 38, 36), thread=(96, 82, 66), panel=(30, 28, 28), panel_finish="paint", knob="cream", knobs=8, piping=(212, 180, 120), ink=(236, 210, 150), corners=False),
    "lonestar": Amp("Messy Star", "serif", shell=(36, 34, 34), cloth=(166, 140, 98), thread=(96, 70, 42), panel=(32, 30, 30), panel_finish="paint", is_panel_on_top=True, knob="cream", knobs=9, piping=(210, 186, 140), ink=(70, 34, 18)),
    "hughes": Amp("BLUE KETTLE", "plain", shell=(30, 32, 38), grille="tubes", cloth=(10, 22, 56), thread=(70, 140, 255), panel=(176, 180, 188), knob="black", knobs=9, ink=(170, 205, 255), lamp=(70, 140, 255)),
    "soldano": Amp("SOLO 100", "tall", shell=(26, 26, 27), grille="diamonds", cloth=(34, 34, 36), thread=(84, 86, 92), panel=(22, 22, 24), panel_finish="paint", knob="silver", knobs=9, ink=(230, 60, 46), lamp=(255, 60, 40)),
}


def draw_name(image, amp, grille):
    middle = (grille[1] + grille[3]) / 2
    if amp.grille in ("tubes", "slats"):
        plate = (SIZE[0] / 2 - 62, middle - 13, SIZE[0] / 2 + 62, middle + 13)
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
