"""Draws amps with the layout of the real ones: racks with handles, small metal boxes, big heads and combos.
The controls are tuples of a kind and its place in the picture of 397 x 133"""
from dataclasses import dataclass

from PIL import Image, ImageDraw, ImageFilter

import parts
from parts import S

BLUE, GREEN, WHITE, RED = (70, 120, 255), (70, 230, 60), (226, 228, 232), (255, 60, 40)
SLIDES = (0.30, 0.62, 0.44, 0.40, 0.58, 0.28, 0.5, 0.36, 0.6, 0.42, 0.3)


@dataclass(frozen=True)
class Head:
    name: str
    letters: str
    ink: tuple
    body: str                          # rack, box or case
    front: tuple                       # color of the metal
    controls: tuple
    finish: str = "paint"
    place: tuple = (12, 24, 385, 114)
    marks: tuple = (206, 206, 200)     # around the knobs


def draw_sliders(image, left, right, top, bottom, count, color):
    glow = Image.new("RGBA", image.size, (0, 0, 0, 0))
    lines = Image.new("RGBA", image.size, (0, 0, 0, 0))
    light = tuple(int(part + (255 - part) * 0.5) for part in color)
    for index in range(count):
        x = left + (right - left) * index / (count - 1)
        y = top + (bottom - top) * SLIDES[index]
        ImageDraw.Draw(glow).rectangle(parts.scaled((x - 3.5, top, x + 3.5, bottom)), fill=(*color, 210))
        draw = ImageDraw.Draw(lines)
        draw.rounded_rectangle(parts.scaled((x - 1.7, top, x + 1.7, bottom)), 2 * S, fill=(*light, 255))
        draw.rounded_rectangle(parts.scaled((x - 4.6, y - 3, x + 4.6, y + 3)), S, fill=(24, 24, 27, 255))
        draw.line(parts.scaled((x - 3.6, y, x + 3.6, y)), fill=(235, 235, 240, 255), width=S)
    image.alpha_composite(glow.filter(ImageFilter.GaussianBlur(3 * S)))
    image.alpha_composite(lines)


def draw_strip(image, head, left, top, right, bottom, color, finish="brushed"):
    parts.place(image, lambda size: parts.FINISHES[finish](size, color), (left, top, right, bottom), 1)
    parts.edge(image, (left, top, right, bottom), 1, 110, 150)


def draw_cloth(image, head, left, top, right, bottom, grille, cloth, thread):
    box = (left, top, right, bottom)
    parts.place(image, lambda size: parts.GRILLES[grille](size, cloth, thread), box, 1)
    parts.edge(image, box, 1, 70, 210, 1.4, is_raised=False)


def draw_outline(image, head, left, top, right, bottom, color):
    ImageDraw.Draw(image).rounded_rectangle(parts.scaled((left, top, right, bottom)), 2 * S, outline=(*color, 255), width=int(1.4 * S))


def draw_handle(image, head, color):
    middle, top = (head.place[0] + head.place[2]) / 2, head.place[1]
    strap = (middle - 40, top - 8, middle + 40, top - 2)
    parts.shadow(image, strap, 3, (0, 2), 1.5)
    parts.place(image, lambda size: parts.tolex(size, color, 12), strap, 3)
    parts.edge(image, strap, 3, 100, 120)
    for x in (middle - 42, middle + 42):
        foot = (x - 6, top - 7, x + 6, top + 1)
        parts.place(image, lambda size: parts.brushed(size, (196, 198, 202)), foot, 1.5)
        parts.edge(image, foot, 1.5)


def draw_name(image, head, left, top, right, bottom):
    parts.lettering(image, head.name, head.letters, (left, top, right, bottom), head.ink)


def draw_text(image, head, left, top, right, bottom, text, letters, color):
    parts.lettering(image, text, letters, (left, top, right, bottom), color)


def draw_badge(image, head, left, top, right, bottom):
    box = (left, top, right, bottom)
    draw_strip(image, head, *box, (22, 22, 24), "paint")
    draw_outline(image, head, *box, WHITE)
    draw_name(image, head, left + 8, top + 4, right - 8, bottom - 4)


def draw_knobs(image, head, left, right, y, count, diameter, style):
    for index in range(count):
        x = left + (right - left) * index / max(count - 1, 1)
        parts.put_knob(image, x, y, diameter, style, ((index * 5 + count) % 7 - 3) * 0.33, head.marks)


def draw_eq(image, head, left, right, top, bottom, count, color):
    draw_sliders(image, left, right, top, bottom, count, color)


def draw_jack(image, head, x, y):
    parts.ball(image, x, y, 5.6, (150, 150, 154))
    parts.ball(image, x, y, 3.1, (20, 20, 22))


def draw_lamp(image, head, x, y, color):
    parts.lamp(image, x, y, 3.2, color)


def draw_toggle(image, head, x, y):
    parts.toggle(image, x, y)


def draw_rocker(image, head, x, y, color=(30, 30, 33)):
    box = (x - 6, y - 9, x + 6, y + 9)
    parts.place(image, lambda size: parts.paint(size, color), box, 1.5)
    parts.edge(image, box, 1.5, 190, 190, 1.4)
    ImageDraw.Draw(image).line(parts.scaled((x - 5, y, x + 5, y)), fill=(0, 0, 0, 160), width=S)


def draw_meter(image, head, left, top, right, bottom):
    parts.place(image, lambda size: parts.paint(size, (20, 20, 22)), (left, top, right, bottom), 3)
    parts.place(image, lambda size: parts.paint(size, (255, 206, 92)), (left + 4, top + 4, right - 4, bottom - 4), 2)
    x, y, reach = (left + right) / 2 * S, (bottom - 6) * S, (bottom - top - 15) * S
    draw = ImageDraw.Draw(image)
    draw.arc([x - reach, y - reach, x + reach, y + reach], 215, 325, fill=(70, 44, 16, 255), width=S)
    draw.line([x, y, x - reach // 2, y - reach], fill=(120, 24, 16, 255), width=S)
    parts.edge(image, (left, top, right, bottom), 3, 130, 170)


CONTROLS = {"handle": draw_handle, "strip": draw_strip,
            "cloth": draw_cloth, "outline": draw_outline, "name": draw_name, "text": draw_text, "badge": draw_badge, "knobs": draw_knobs, "eq": draw_eq,
            "jack": draw_jack, "lamp": draw_lamp, "toggle": draw_toggle, "rocker": draw_rocker, "meter": draw_meter}


def draw_rack(image, head):
    left, top, right, bottom = head.place
    parts.shadow(image, head.place, 1, (0, 2.5), 1.6, 190)
    parts.place(image, lambda size: parts.FINISHES[head.finish](size, head.front), head.place, 1)
    parts.edge(image, head.place, 1, 170, 180, 1.4)
    for x in (left + 7, right - 7):
        for y in (top + 11, bottom - 11):
            ImageDraw.Draw(image).rounded_rectangle(parts.scaled((x - 4, y - 2, x + 4, y + 2)), 2 * S, fill=(10, 10, 11, 255))
    for x in (left + 22, right - 22):
        grip = (x - 4.5, top + 7, x + 4.5, bottom - 7)
        parts.shadow(image, grip, 4, (2.5, 3.5), 2, 190)
        parts.place(image, lambda size: parts.brushed(size, (186, 188, 192)), grip, 4)
        parts.edge(image, grip, 4, 190, 170, 1.4)
        ImageDraw.Draw(image).line(parts.scaled((x - 1.5, top + 13, x - 1.5, bottom - 13)), fill=(255, 255, 255, 130), width=S)


def draw_box(image, head):
    left, top, right, bottom = head.place
    for x in (left + 24, right - 42):
        parts.place(image, lambda size: parts.paint(size, (20, 20, 21)), (x, bottom - 1, x + 18, bottom + 4), 1)
    parts.shadow(image, head.place, 6, (0, 2.5), 1.6, 190)
    parts.place(image, lambda size: parts.FINISHES[head.finish](size, head.front), head.place, 6)
    parts.edge(image, head.place, 6, 190, 180, 1.6)
    for x in (left + 7, right - 7):
        for y in (top + 7, bottom - 7):
            parts.screw(image, x, y)


def draw_case(image, head):
    left, top, right, bottom = head.place
    for x in (left + 30, right - 46):
        parts.place(image, lambda size: parts.paint(size, (24, 24, 25)), (x, bottom - 1, x + 16, bottom + 4), 1)
    parts.shadow(image, head.place, 4, (0, 2.5), 1.6, 190)
    finish = head.finish if head.finish in ("tweed", "wood") else "tolex"
    parts.place(image, lambda size: parts.FINISHES[finish](size, head.front), head.place, 4)
    parts.edge(image, head.place, 4, 120, 190, 1.6)
    if finish != "tolex":
        return
    for x in (left, right - 12):
        for y in (top, bottom - 12):
            corner = (x, y, x + 12, y + 12)
            parts.place(image, lambda size: parts.brushed(size, (150, 150, 154)), corner, 3)
            parts.edge(image, corner, 3, 130, 160)
            parts.screw(image, x + 6, y + 6)


BODIES = {"rack": draw_rack, "box": draw_box, "case": draw_case}


def draw(head, size):
    image = Image.new("RGBA", (size[0] * S, size[1] * S), (0, 0, 0, 0))
    BODIES[head.body](image, head)
    for kind, *values in head.controls:
        CONTROLS[kind](image, head, *values)
    return image.resize(size, Image.LANCZOS)
