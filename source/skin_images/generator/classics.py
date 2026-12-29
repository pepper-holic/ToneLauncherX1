"""Pedals that remind of a well-known one: its color, housing and knobs, but no logo or artwork of it"""
import numpy as np
from PIL import Image, ImageDraw

import parts
from parts import S

WHITE, BLACK = (240, 240, 236), (22, 20, 20)
STEEL = (176, 178, 182)
TOP, BOTTOM = 5, 127
MIDDLE = 163 / 2


def housing(image, width, color, finish="paint", radius=3.5):
    """draws the body with a jack on each side"""
    left, right = MIDDLE - width / 2, MIDDLE + width / 2
    body = (left, TOP, right, BOTTOM)
    parts.shadow(image, body, radius, (0, 2.5), 1.5, 190)
    jacks(image, left, right, 42)
    parts.place(image, lambda size: parts.FINISHES[finish](size, color), body, radius)
    parts.edge(image, body, radius, 150, 170, 1.8)
    return left, right


def jacks(image, left, right, top):
    for x in (left - 3.5, right - 1.5):
        box = (x, top, x + 5, top + 11)
        parts.place(image, lambda size: parts.brushed(size, (150, 150, 154)), box, 0.8)
        parts.edge(image, box, 0.8)


def panel(image, box, color, finish="paint", radius=1.5, is_raised=True):
    parts.place(image, lambda size: parts.FINISHES[finish](size, color), box, radius)
    parts.edge(image, box, radius, 110, 150, 1, is_raised)


def outline(image, box, color, width=1.0, radius=1.5):
    ImageDraw.Draw(image).rounded_rectangle(parts.scaled(box), radius * S, outline=(*color, 255), width=int(width * S))


def screamer(image, pedal):
    """small and green, with a steel plate as the switch"""
    left, right = housing(image, 74, pedal.color)
    for x, y, turn in ((left + 17, 23, -0.5), (right - 17, 23, 0.5), (MIDDLE, 38, 0.1)):
        parts.put_knob(image, x, y, 21, "black", turn, WHITE)
    parts.lamp(image, MIDDLE, 14, 2, (255, 52, 34))
    panel(image, (left + 5, 54, right - 5, 121), BLACK)
    parts.place(image, lambda size: parts.brushed(size, (206, 208, 210)), (left + 8, 57, right - 8, 74))
    parts.lettering(image, pedal.name, "wide", (left + 10, 59, right - 10, 72), (24, 70, 130), False)
    panel(image, (left + 8, 78, right - 8, 118), STEEL, "brushed", 1.5)


def treadle(image, pedal):
    """a compact one with a big rubber plate"""
    left, right = housing(image, 74, pedal.color)
    panel(image, (left + 5, 11, right - 5, 38), BLACK, is_raised=False)
    for index, turn in enumerate((-0.6, 0.2, 0.7)):
        parts.put_knob(image, MIDDLE + (index - 1) * 20, 25, 16, "black", turn, WHITE)
    parts.lamp(image, MIDDLE, 44, 1.8, (255, 52, 34))
    parts.lettering(image, pedal.name, "wide", (left + 6, 49, right - 6, 63), BLACK, False)
    plate = (left + 5, 69, right - 5, 122)
    parts.shadow(image, plate, 2, (0, 1.5), 1.2, 170)
    panel(image, plate, (34, 34, 36), "hammered", 2)
    draw = ImageDraw.Draw(image)
    for y in range(78, 118, 5):
        draw.line(parts.scaled((left + 11, y, right - 11, y)), fill=(12, 12, 13, 255), width=int(1.4 * S))
    parts.screw(image, MIDDLE, 73.5, 2)


def rodent(image, pedal):
    """black with big white letters in a frame"""
    left, right = housing(image, 112, pedal.color, "hammered")
    for index, turn in enumerate((-0.6, 0.1, 0.6)):
        parts.put_knob(image, MIDDLE + (index - 1) * 34, 25, 24, "black", turn, WHITE)
    frame = (left + 9, 47, right - 9, 91)
    outline(image, frame, WHITE, 1.4)
    parts.lettering(image, pedal.name, "tall", (frame[0] + 6, frame[1] + 6, frame[2] - 6, frame[3] - 6), WHITE, False)
    parts.stomp(image, MIDDLE, 109)
    parts.lamp(image, MIDDLE + 24, 109, 2.2, (255, 52, 34))


def muffin(image, pedal):
    """wide bare metal, the lower part is black. Big red letters are between them"""
    left, right = housing(image, 130, pedal.color, "brushed", 2)
    for index, turn in enumerate((-0.5, 0.1, 0.6)):
        parts.put_knob(image, MIDDLE + (index - 1) * 40, 26, 27, "black", turn, BLACK)
    ImageDraw.Draw(image).rectangle(parts.scaled((left + 5, 72, right - 5, BOTTOM - 5)), fill=(*BLACK, 255))
    panel(image, (left + 5, 47, right - 5, 82), pedal.ink)
    parts.lettering(image, pedal.name.upper(), "wide", (left + 11, 52, right - 11, 77), WHITE)
    parts.stomp(image, MIDDLE, 104)
    parts.lamp(image, MIDDLE + 24, 104, 2.2, (255, 52, 34))


def round_face(image, pedal):
    """a round housing with two knobs as the eyes and a wedge of black rubber"""
    radius = (BOTTOM - TOP) / 2
    middle = TOP + radius
    body = (MIDDLE - radius, TOP, MIDDLE + radius, BOTTOM)
    parts.shadow(image, body, radius, (0, 2.5), 1.5, 190)
    parts.place(image, lambda size: parts.hammered(size, pedal.color), body, radius)
    parts.edge(image, body, radius, 150, 170, 1.8)
    wedge = [(MIDDLE - 9, middle + 3), (MIDDLE + 9, middle + 3), (MIDDLE + 35, BOTTOM - 14), (MIDDLE, BOTTOM - 4), (MIDDLE - 35, BOTTOM - 14)]
    draw = ImageDraw.Draw(image)
    draw.polygon([(x * S, y * S) for x, y in wedge], fill=(20, 20, 21, 255))
    for step in range(-4, 5):
        draw.line(parts.scaled((MIDDLE + step * 1.8, middle + 5, MIDDLE + step * 7, BOTTOM - 13)), fill=(46, 46, 48, 255), width=S // 2 + 1)
    for side in (-1, 1):
        parts.put_knob(image, MIDDLE + side * 33, middle - 26, 24, "black", side * 0.4, WHITE)
    parts.lettering(image, pedal.name, "hand", (MIDDLE - 38, middle - 17, MIDDLE + 38, middle), WHITE)
    parts.stomp(image, MIDDLE, middle + 27)


def one_knob(image, pedal):
    """a small plain box with one big knob and a framed name"""
    left, right = housing(image, 70, pedal.color)
    parts.put_knob(image, MIDDLE, 29, 32, "black", 0.3, BLACK)
    frame = (MIDDLE - 25, 57, MIDDLE + 25, 77)
    outline(image, frame, BLACK, 1.6, 4)
    parts.lettering(image, pedal.name, "wide", (frame[0] + 5, frame[1] + 4, frame[2] - 5, frame[3] - 4), BLACK, False)
    parts.lamp(image, MIDDLE, 86, 2, (255, 52, 34))
    parts.stomp(image, MIDDLE, 106)


def droning(image, pedal):
    """wide and black, with red waves around the middle and three switches"""
    left, right = housing(image, 150, pedal.color)
    for index, turn in enumerate((-0.6, 0.2, 0.5, -0.2, 0.7)):
        parts.put_knob(image, MIDDLE + (index - 2) * 28, 20, 18, "silver", turn, WHITE)
    draw = ImageDraw.Draw(image)
    for step in range(1, 7):
        reach = 8 + step * 8
        area = parts.scaled((MIDDLE - reach, 62 - step * 4.6, MIDDLE + reach, 62 + step * 4.6))
        draw.ellipse(area, outline=(214, 40, 34, 255), width=int(2.2 * S))
    parts.ball(image, MIDDLE, 62, 6, (214, 40, 34))
    parts.lettering(image, pedal.name, "plain", (MIDDLE - 34, 92, MIDDLE + 34, 102), WHITE, False)
    for side in (-1, 0, 1):
        parts.stomp(image, MIDDLE + side * 52, 113, 7)


def golden(image, pedal):
    """wide and golden with dark red knobs, and a horseshoe"""
    left, right = housing(image, 150, pedal.color, "brushed", 5)
    for index, turn in enumerate((-0.5, 0.2, 0.6)):
        parts.put_knob(image, MIDDLE + (index - 1) * 44, 27, 25, "red", turn, pedal.ink)
    x, y = left + 38, 76
    draw = ImageDraw.Draw(image)
    ink = (*pedal.ink, 255)
    draw.arc(parts.scaled((x - 21, y - 22, x + 21, y + 24)), 122, 58, fill=ink, width=int(8 * S))
    for angle in np.linspace(-np.pi * 1.22, np.pi * 0.22, 7):
        parts.ball(image, x + 17 * np.cos(angle), y + 1 + 19 * np.sin(angle), 1.3, pedal.color)
    parts.lettering(image, pedal.name, "serif", (x + 28, 58, right - 9, 86), pedal.ink, False)
    parts.stomp(image, right - 38, 107)
    parts.lamp(image, right - 62, 107, 2.2, (255, 52, 34))


DESIGNS = {f.__name__: f for f in (screamer, treadle, rodent, muffin, round_face, one_knob, golden, droning)}


def draw(pedal, size):
    image = Image.new("RGBA", (size[0] * S, size[1] * S), (0, 0, 0, 0))
    DESIGNS[pedal.design](image, pedal)
    return image.resize(size, Image.LANCZOS)
