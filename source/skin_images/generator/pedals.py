"""Pedals. Each is a combination of housing, artwork and knobs"""
from dataclasses import dataclass

import numpy as np
from PIL import Image, ImageChops, ImageDraw

import classics
import parts
from parts import S

SIZE = (163, 133)
CREAM, INK = (240, 232, 210), (26, 24, 24)
WIDTHS = {"small": 72, "medium": 98, "wide": 150}
# in parts of the housing, x and y
KNOB_PLACES = {
    "two": [(0.27, 0.17), (0.73, 0.17)],
    "row": [(0.2, 0.18), (0.5, 0.18), (0.8, 0.18)],
    "triangle": [(0.27, 0.15), (0.73, 0.15), (0.5, 0.36)],
    "square": [(0.27, 0.14), (0.73, 0.14), (0.27, 0.36), (0.73, 0.36)],
    "five": [(0.13, 0.17), (0.315, 0.17), (0.5, 0.17), (0.685, 0.17), (0.87, 0.17)],
    "one": [(0.5, 0.22)],
}


@dataclass(frozen=True)
class Pedal:
    name: str
    letters: str = "plain"
    color: tuple = INK
    art: str = "rings"
    ink: tuple = CREAM
    finish: str = "paint"
    shape: str = "small"
    layout: str = "triangle"
    knob: str = "black"
    knob_size: float = 21
    lamp: tuple = (255, 52, 34)
    stomps: int = 1
    design: str = ""  # one of classics.py, that only uses the name, the color and the ink


PEDALS = {
    "bigmuff": Pedal("Muffin", color=(192, 192, 188), ink=(190, 30, 32), design="muffin"),
    "bossblk": Pedal("CHIEF DIST", "plain", (40, 40, 43), "stripes", (200, 200, 204), "hammered", layout="two"),
    "bossslvr": Pedal("CHIEF METAL", "plain", (176, 178, 184), "stripes", INK, "sparkle", layout="two"),
    "bossyel": Pedal("CHIEF", color=(236, 178, 24), design="treadle"),
    "fuzzred": Pedal("Fuzzy Head", color=(178, 32, 30), design="round_face"),
    "fuzzslvr": Pedal("ROUND FUZZ", "tall", (196, 196, 192), "rings", INK, "hammered", "medium", "two", "black", 25),
    "ibnzblue": Pedal("Banana", "script", (40, 146, 206), "swell", CREAM, layout="square", knob="cream", knob_size=18),
    "ibnzdblu": Pedal("BANANA", "plain", (34, 52, 128), "swell", (150, 190, 240), "sparkle", layout="square", knob="silver", knob_size=18),
    "ibnzgrn": Pedal("Green Scream", color=(66, 172, 74), design="screamer"),
    "ibnzred": Pedal("BANANA", "tall", (184, 34, 34), "peaks", CREAM, knob="cream"),
    "klongld": Pedal("Clone", color=(206, 160, 78), ink=(92, 40, 24), design="golden"),
    "lifepdl": Pedal("AFTERLIFE", color=(28, 28, 30), design="droning"),
    "mngglry": Pedal("Morning Tea", "slab", (186, 158, 70), "sun", (52, 40, 22), "hammered", "medium", knob="cream", lamp=(255, 70, 50)),
    "mxrdbbl": Pedal("MIXER DOUBLE", "plain", (36, 36, 38), "grid", (196, 196, 196), "hammered", "wide", "row", "silver", 25, stomps=2),
    "mxrdblrd": Pedal("MIXER DOUBLE", "wide", (186, 32, 34), "grid", CREAM, shape="wide", layout="row", knob="cream", knob_size=25, stomps=2),
    "mxrsngbk": Pedal("MIXER", "plain", (46, 44, 46), "moon", (206, 200, 186), layout="two", knob="silver"),
    "mxrsnggd": Pedal("Mixer", "serif", (178, 134, 74), "moon", INK, "brushed", layout="two"),
    "mxrsnggn": Pedal("MIXER ECHO", "tall", (92, 186, 48), "bolts", INK, layout="one", knob_size=30),
    "mxrsgorg": Pedal("MIXER", color=(232, 100, 28), design="one_knob"),
    "mxrsngwh": Pedal("Mixer", "hand", (222, 216, 200), "contours", (46, 96, 130), layout="triangle", knob="blue"),
    "mxrsngyl": Pedal("MIXER DIST", "tall", (226, 186, 36), "bolts", INK, layout="triangle"),
    "ratyell": Pedal("MOUSE", color=(30, 30, 32), design="rodent"),
}

# without a name in the EEZ Studio projects
MORE_PEDALS = {
    "mxrred": Pedal("RIOT", "wide", (188, 30, 42), "bolts", CREAM, layout="row", knob_size=18, knob="cream"),
    "klonslv": Pedal("Clone S", color=(196, 202, 210), ink=(28, 58, 94), design="golden"),
    "bassmuf": Pedal("MUFFIN BASS", "wide", (38, 104, 64), "peaks", CREAM, "hammered", "medium", "row", "silver", 22),
    "tnxpedal": Pedal("Tone Launcher X1", "plain", (44, 46, 48), "rings", (226, 230, 232), "hammered", "wide", "row", "silver", 25, (70, 230, 100)),
}


def artwork(name, size, ink):
    """a picture of simple shapes, size in pixels"""
    width, height = size
    layer = Image.new("RGBA", size, (*ink, 0))
    draw = ImageDraw.Draw(layer)
    color = (*ink, 235)
    line = int(1.5 * S)
    middle = width / 2
    x = np.arange(0, width + 8, 8)

    if name == "waves":
        for row in range(5):
            y = height * (0.2 + 0.15 * row) + height * 0.1 * np.sin(x / width * 12 + row * 0.7) * np.sin(np.pi * x / width)
            draw.line(list(zip(x, y)), fill=color, width=line + row)
    elif name == "swell":
        for row in range(4):
            y = height * (0.3 + 0.2 * row) + height * 0.09 * np.sin(x / width * 9 + row * 1.6)
            draw.polygon(list(zip(x, y)) + [(width, height), (0, height)], fill=(*ink, 48 + 34 * row))
    elif name == "stripes":
        for index, thick in enumerate((16, 10, 6, 3)):
            top = height * (0.22 + 0.17 * index)
            draw.polygon([(0, top + width * 0.2), (width, top - width * 0.2), (width, top - width * 0.2 + thick * S / 2), (0, top + width * 0.2 + thick * S / 2)], fill=color)
    elif name == "rings":
        for index in range(6):
            radius = height * (0.12 + 0.11 * index)
            draw.ellipse([middle - radius, height * 0.48 - radius, middle + radius, height * 0.48 + radius], outline=(*ink, 235 - 32 * index), width=line)
    elif name == "sun":
        radius, y = height * 0.2, height * 0.56
        draw.pieslice([middle - radius, y - radius, middle + radius, y + radius], 180, 360, fill=color)
        for step in range(11):
            angle = np.pi * (step + 0.5) / 11
            reach = height * (0.5 if step % 2 else 0.4)
            draw.line([middle - np.cos(angle) * radius * 1.25, y - np.sin(angle) * radius * 1.25, middle - np.cos(angle) * reach, y - np.sin(angle) * reach], fill=color, width=line)
        for row in range(3):
            half = width * (0.36 - 0.09 * row)
            draw.line([middle - half, y + (6 + 12 * row), middle + half, y + (6 + 12 * row)], fill=color, width=line)
    elif name == "peaks":
        for left, top, right, alpha in ((0.02, 0.38, 0.6, 120), (0.42, 0.28, 0.98, 170), (0.2, 0.5, 0.76, 240)):
            draw.polygon([(left * width, height * 0.82), ((left + right) / 2 * width, height * top), (right * width, height * 0.82)], fill=(*ink, alpha))
    elif name == "leaf":
        for side in (-1, 1):
            for step in range(4):
                y = height * (0.84 - 0.16 * step)
                reach = width * (0.34 - 0.055 * step)
                draw.polygon([(middle, y), (middle + side * reach * 0.45, y - height * 0.15), (middle + side * reach, y - height * 0.14), (middle + side * reach * 0.6, y - height * 0.03)], fill=color)
        draw.line([middle, height * 0.92, middle, height * 0.16], fill=color, width=line)
    elif name == "grid":
        horizon = height * 0.34
        for step in range(-9, 10):
            draw.line([middle + step * width * 0.035, horizon, middle + step * width * 0.16, height * 0.95], fill=(*ink, 190), width=S // 2 + 1)
        for row in range(7):
            y = horizon + (height * 0.61) * (row / 6) ** 1.7
            draw.line([0, y, width, y], fill=(*ink, 190), width=S // 2 + 1)
    elif name == "moon":
        radius, y = height * 0.3, height * 0.5
        draw.ellipse([middle - radius, y - radius, middle + radius, y + radius], fill=color)
        cut = Image.new("L", size, 255)
        ImageDraw.Draw(cut).ellipse([middle - radius * 0.45, y - radius * 1.2, middle + radius * 1.6, y + radius * 0.85], fill=0)
        layer.putalpha(ImageChops.multiply(layer.getchannel("A"), cut))
        draw = ImageDraw.Draw(layer)
        for px, py, r in ((0.62, 0.36, 5), (0.74, 0.56, 3.4), (0.58, 0.58, 2.6)):
            draw.ellipse([px * width - r, py * height - r, px * width + r, py * height + r], fill=color)
    elif name == "bolts":
        for shift, scale in ((0.24, 0.7), (0.5, 1.0), (0.76, 0.7)):
            points = [(0.12, -0.36), (-0.2, 0.06), (0.0, 0.06), (-0.1, 0.36), (0.2, -0.06), (0.02, -0.06)]
            draw.polygon([(shift * width + px * height * scale * 0.8, height * 0.5 + py * height * scale) for px, py in points], fill=color)
    elif name == "contours":
        angle = np.linspace(0, 2 * np.pi, 90)
        for index in range(6):
            radius = height * (0.08 + 0.09 * index) * (1 + 0.16 * np.sin(angle * 3 + index * 0.4) + 0.08 * np.cos(angle * 2))
            draw.line(list(zip(middle + 1.5 * radius * np.cos(angle), height * 0.5 + radius * np.sin(angle))), fill=color, width=S // 2 + 2)
    return layer


def draw(pedal):
    if pedal.design:
        return classics.draw(pedal, SIZE)
    image = Image.new("RGBA", (SIZE[0] * S, SIZE[1] * S), (0, 0, 0, 0))
    width = WIDTHS[pedal.shape]
    left, right = (SIZE[0] - width) / 2, (SIZE[0] + width) / 2
    top, bottom = 5, 127
    body = (left, top, right, bottom)
    height = bottom - top

    parts.shadow(image, body, 3.5, (0, 2.5), 1.5, 190)
    for x in (left - 3.5, right - 1.5):
        box = (x, top + height * 0.3, x + 5, top + height * 0.3 + 11)
        parts.place(image, lambda size: parts.brushed(size, (150, 150, 154)), box, 0.8)
        parts.edge(image, box, 0.8)
    parts.place(image, lambda size: parts.FINISHES[pedal.finish](size, pedal.color), body, 3.5)
    parts.edge(image, body, 3.5, 150, 170, 1.8)

    knobs = KNOB_PLACES[pedal.layout]
    art_top = top + height * (max(y for _, y in knobs)) + pedal.knob_size / 2 + 5
    art = (left + 6, art_top, right - 6, bottom - 43)
    parts.place(image, lambda size: artwork(pedal.art, size, pedal.ink), art, 1.5)
    is_dark_ink = sum(pedal.ink) < 300
    parts.lettering(image, pedal.name, pedal.letters, (left + 8, bottom - 41, right - 8, bottom - 26), pedal.ink, not is_dark_ink)
    frame = ImageDraw.Draw(image)
    frame.rounded_rectangle(parts.scaled((left + 4, top + 4, right - 4, bottom - 4)), 2 * S, outline=(*pedal.ink, 150), width=int(0.8 * S))

    for index, (x, y) in enumerate(knobs):
        parts.put_knob(image, left + width * x, top + height * y + 1, pedal.knob_size, pedal.knob, ((index * 4 + len(pedal.art)) % 7 - 3) * 0.34, pedal.ink)
    foot = bottom - 14
    if pedal.stomps == 2:
        for x in (0.2, 0.8):
            parts.stomp(image, left + width * x, foot)
        parts.lamp(image, SIZE[0] / 2, foot, 2.4, pedal.lamp)
    else:
        parts.stomp(image, SIZE[0] / 2, foot)
        parts.lamp(image, SIZE[0] / 2 + 19, foot, 2.2, pedal.lamp)
    return image.resize(SIZE, Image.LANCZOS)
