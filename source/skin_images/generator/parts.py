"""Materials and hardware for the skins. Everything is drawn here, nothing is copied from a product.

Sizes are in pixels of the finished picture, S is the oversampling.
"""
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

S = 4


def noise(width, height, blur, seed):
    values = (np.random.default_rng(seed).random((height, width)) * 255).astype(np.uint8)
    level = np.asarray(Image.fromarray(values).filter(ImageFilter.GaussianBlur(blur)), float)
    level -= level.mean()
    return level / max(np.abs(level).max(), 1e-6)


def tint(color, level):
    pixels = np.asarray(color, float)[None, None, :] * level[..., None]
    return Image.fromarray(np.clip(pixels, 0, 255).astype(np.uint8)).convert("RGBA")


def tolex(size, color, seed=1):
    grain = noise(*size, 2.2, seed)
    relief = grain - np.roll(np.roll(grain, 2, 0), 2, 1)
    return tint(color, 1 + 0.16 * grain + 0.38 * relief)


def brushed(size, color, seed=2):
    lines = np.random.default_rng(seed).random((size[1], size[0] // 40 + 2))
    image = Image.fromarray((lines * 255).astype(np.uint8)).resize(size, Image.BICUBIC)
    level = np.asarray(image, float) / 255 - 0.5
    across = np.linspace(0, 1, size[0])[None, :]
    down = np.linspace(1.1, 0.88, size[1])[:, None]
    return tint(color, (1 + 0.15 * level + 0.13 * np.cos((across - 0.35) * 7)) * down)


def paint(size, color, seed=3):
    down = np.linspace(1.12, 0.84, size[1])[:, None]
    return tint(color, down * (1 + 0.03 * noise(*size, 1, seed)))


def hammered(size, color, seed=4):
    bumps = noise(*size, 5, seed)
    relief = bumps - np.roll(np.roll(bumps, 4, 0), 4, 1)
    return tint(color, np.linspace(1.08, 0.86, size[1])[:, None] * (1 + 0.55 * relief))


def sparkle(size, color, seed=5):
    random = np.random.default_rng(seed)
    flakes = random.random((size[1] // 3 + 1, size[0] // 3 + 1)) ** 9
    image = Image.fromarray((flakes * 255).astype(np.uint8)).resize(size, Image.NEAREST)
    level = np.asarray(image, float) / 255
    return tint(color, np.linspace(1.05, 0.8, size[1])[:, None] * (0.9 + 1.0 * level))


def wood(size, color, seed=6):
    y, x = np.mgrid[0:size[1], 0:size[0]]
    bend = 26 * noise(*size, 60, seed)
    grain = np.sin((y + bend + 5 * np.sin(x / 210)) / 4.3) * 0.5 + np.sin((y + bend) / 13) * 0.5
    fine = np.asarray(Image.fromarray((np.random.default_rng(seed).random((size[1], size[0] // 60 + 2)) * 255)
                                      .astype(np.uint8)).resize(size, Image.BICUBIC), float) / 255 - 0.5
    return tint(color, 0.94 + 0.12 * grain + 0.2 * fine)


def tweed(size, color, seed=7):
    """cloth with fine diagonal stripes"""
    y, x = np.mgrid[0:size[1], 0:size[0]]
    level = 0.86 + 0.2 * (((x + y) // 5) % 3 == 0) - 0.16 * (((x - y) // 4) % 4 == 0) + 0.05 * noise(size[0], size[1], 1, seed)
    return tint(color, level)


def weave(size, color, thread):
    y, x = np.mgrid[0:size[1], 0:size[0]]
    cell = 10
    over = ((x // cell + y // cell) % 2) == 0
    along = np.where(over, y % cell, x % cell) / cell
    level = 0.72 + 0.42 * np.sin(np.pi * along)
    colors = np.where(((x // cell) % 6 == 0)[..., None] & over[..., None], thread, color)
    return Image.fromarray(np.clip(colors * level[..., None], 0, 255).astype(np.uint8)).convert("RGBA")


def ribbed(size, color, thread):
    x = np.arange(size[0])[None, :].repeat(size[1], 0)
    level = 0.6 + 0.5 * np.sin(np.pi * (x % 14) / 14)
    colors = np.where(((x // 14) % 5 == 0)[..., None], thread, color)
    fine = 1 + 0.1 * noise(*size, 0.7, 8)
    return Image.fromarray(np.clip(colors * (level * fine)[..., None], 0, 255).astype(np.uint8)).convert("RGBA")


def diamonds(size, color, thread):
    y, x = np.mgrid[0:size[1], 0:size[0]]
    a, b = (x + y) % 30, (x - y) % 30
    line = (a < 5) | (b < 5)
    level = np.where(line, 1, 0.8 + 0.25 * np.sin(np.pi * a / 30))
    colors = np.where(line[..., None], thread, color)
    return Image.fromarray(np.clip(colors * level[..., None], 0, 255).astype(np.uint8)).convert("RGBA")


def perforated(size, color, _thread):
    y, x = np.mgrid[0:size[1], 0:size[0]]
    shifted = x + (y // 16 % 2) * 9
    distance = np.hypot(shifted % 18 - 9, y % 16 - 8)
    level = np.where(distance < 5, 0.12, np.where((distance < 6.4) & (y % 16 > 8), 1.35, 1))
    return tint(color, level * np.linspace(1.08, 0.85, size[1])[:, None])


def slats(size, color, thread):
    y = np.arange(size[1])[:, None].repeat(size[0], 1) % 34
    level = np.where(y < 26, 1.12 - 0.012 * y, 0.14)
    image = np.asarray(wood(size, color, 9), float)[..., :3]
    return Image.fromarray(np.clip(image * level[..., None], 0, 255).astype(np.uint8)).convert("RGBA")


def tubes(size, color, glow):
    """a dark window with glowing tubes behind bars"""
    image = tint(color, np.linspace(0.5, 1.0, size[1])[:, None].repeat(size[0], 1))
    light = Image.new("RGBA", size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(light)
    count = 6
    for index in range(count):
        middle = size[0] * (index + 0.5) / count
        half = size[1] * 0.2
        draw.rounded_rectangle([middle - half, size[1] * 0.16, middle + half, size[1] * 1.1], half, fill=(*glow, 70))
        draw.rectangle([middle - half * 0.4, size[1] * 0.42, middle + half * 0.4, size[1] * 0.95], fill=(*glow, 255))
    image.alpha_composite(light.filter(ImageFilter.GaussianBlur(14)))
    image.alpha_composite(light.filter(ImageFilter.GaussianBlur(3)))
    draw = ImageDraw.Draw(image)
    for x in range(0, size[0], 44):
        draw.rectangle([x, 0, x + 7, size[1]], fill=(26, 26, 28, 255))
        draw.line([x, 0, x, size[1]], fill=(96, 96, 100, 255), width=2)
    return image


def honeycomb(size, color, glow):
    """a metal mesh with large holes, colored transformers and dim tubes are behind it"""
    image = tint(color, np.linspace(0.6, 1.0, size[1])[:, None].repeat(size[0], 1))
    draw = ImageDraw.Draw(image)
    width, height = size
    for x in (width * 0.12, width * 0.88):
        draw.rounded_rectangle([x - width * 0.075, height * 0.16, x + width * 0.075, height * 1.1], 12, fill=(*glow, 255))
        draw.rectangle([x - width * 0.075, height * 0.3, x + width * 0.075, height * 0.36], fill=tuple(int(c * 0.6) for c in glow) + (255,))
    for index in range(6):
        x = width * (0.29 + 0.084 * index)
        draw.rounded_rectangle([x - 26, height * 0.2, x + 26, height * 1.1], 24, fill=(92, 88, 86, 255))
    image = image.filter(ImageFilter.GaussianBlur(4))
    draw = ImageDraw.Draw(image)
    radius = 19
    across, down = radius * 3 ** 0.5, radius * 1.5
    for row in range(int(height / down) + 2):
        for column in range(int(width / across) + 2):
            x, y = (column + row % 2 / 2) * across, row * down
            corners = [(x + radius * np.sin(np.pi * i / 3), y + radius * np.cos(np.pi * i / 3)) for i in range(7)]
            draw.line(corners, fill=(30, 30, 32, 255), width=7)
    return image


def metal(size, color, _thread):
    """no cloth, the front is a plate"""
    return brushed(size, color)


GRILLES = {f.__name__: f for f in (metal, weave, ribbed, diamonds, perforated, slats, tubes, honeycomb)}
FINISHES = {f.__name__: f for f in (tolex, brushed, paint, hammered, sparkle, wood, tweed)}


def scaled(box):
    return [int(round(v * S)) for v in box]


def place(image, material, box, radius=0):
    """box = left, top, right, bottom"""
    left, top, right, bottom = scaled(box)
    size = (right - left, bottom - top)
    mask = Image.new("L", size, 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, size[0] - 1, size[1] - 1], radius * S, fill=255)
    texture = material(size)
    texture.putalpha(ImageChops.multiply(texture.getchannel("A"), mask))
    image.alpha_composite(texture, (left, top))


def shadow(image, box, radius, offset=(0, 2), blur=3.0, opacity=150):
    layer = Image.new("RGBA", image.size, (0, 0, 0, 0))
    left, top, right, bottom = box
    ImageDraw.Draw(layer).rounded_rectangle(
        scaled((left + offset[0], top + offset[1], right + offset[0], bottom + offset[1])), radius * S, fill=(0, 0, 0, opacity))
    image.alpha_composite(layer.filter(ImageFilter.GaussianBlur(blur * S)))


def edge(image, box, radius, light=110, dark=150, width=1.0, is_raised=True):
    """light from above. Raised parts are lit at the top, sunken ones at the bottom"""
    box = scaled(box)
    layer = Image.new("L", image.size, 0)
    line = max(1, int(width * S))
    ImageDraw.Draw(layer).rounded_rectangle([box[0], box[1], box[2] - 1, box[3] - 1], radius * S, outline=255, width=line)
    fall = np.linspace(1, -1, box[3] - box[1])
    level = np.zeros(image.size[1])
    level[box[1]:box[3]] = fall if is_raised else -fall
    level = level[:, None].repeat(image.size[0], 1) * np.asarray(layer, float) / 255
    for part, color, strength in ((level, 255, light), (-level, 0, dark)):
        overlay = Image.new("RGBA", image.size, (color, color, color, 0))
        overlay.putalpha(Image.fromarray((np.clip(part, 0, 1) * strength).astype(np.uint8)))
        image.alpha_composite(overlay)


KNOBS = {  # skirt, top, pointer
    "gold": ((26, 25, 24), (214, 170, 92), (30, 24, 14)),
    "black": ((22, 22, 23), (58, 58, 60), (240, 238, 230)),
    "silver": ((30, 30, 32), (196, 198, 202), (24, 24, 26)),
    "cream": ((120, 108, 84), (232, 220, 188), (60, 44, 28)),
    "red": ((40, 14, 12), (190, 44, 34), (250, 240, 230)),
    "blue": ((14, 22, 40), (58, 104, 176), (245, 245, 245)),
}


@lru_cache(maxsize=None)
def knob(diameter, style, turn):
    skirt, top, pointer = KNOBS[style]
    size = int(diameter * S)
    y, x = (np.mgrid[0:size, 0:size] - (size - 1) / 2) / (size / 2)
    radius, angle = np.hypot(x, y), np.arctan2(y, x)
    light = (-0.5 * x - y) / np.maximum(radius, 1e-6) / 1.12
    level = np.where(radius > 0.7, 1.0 + 0.5 * light + 0.55 * np.sin(angle * 26), 1)[..., None]
    pixels = np.asarray(skirt, float) * np.maximum(level, 0.25)
    metal = 1 + 0.22 * np.cos(2 * (angle + 2.2)) - 0.1 * y
    metal = np.where(radius > 0.58, 1.05 + 0.4 * light, metal)[..., None]
    pixels = np.where((radius < 0.68)[..., None], np.asarray(top, float) * metal, pixels)
    along = x * np.sin(turn) - y * np.cos(turn)
    beside = x * np.cos(turn) + y * np.sin(turn)
    pixels = np.where(((np.abs(beside) < 0.085) & (along > 0.12) & (along < 0.93))[..., None], pointer, pixels)
    alpha = np.clip((1 - radius) * size / 2, 0, 1) * 255
    return Image.fromarray(np.dstack([np.clip(pixels, 0, 255), alpha]).astype(np.uint8))


def put_knob(image, x, y, diameter, style, turn=0.0, marks=None):
    if marks:
        draw = ImageDraw.Draw(image)
        for step in range(11):
            angle = np.radians(-140 + 28 * step)
            inner, outer = diameter / 2 + 1.6, diameter / 2 + (3.6 if step % 5 == 0 else 2.8)
            draw.line([(x + inner * np.sin(angle)) * S, (y - inner * np.cos(angle)) * S,
                       (x + outer * np.sin(angle)) * S, (y - outer * np.cos(angle)) * S], fill=(*marks, 255), width=2)
    half = diameter / 2
    shadow(image, (x - half, y - half, x + half, y + half), half, (0.8, 2.2), 1.2, 170)
    image.alpha_composite(knob(diameter, style, round(turn, 2)), (int((x - half) * S), int((y - half) * S)))


def ball(image, x, y, radius, color):
    draw = ImageDraw.Draw(image)
    for step in range(14):
        part = 1 - step / 14
        shift = radius * 0.34 * (1 - part)
        fill = tuple(int(min(255, c * (0.42 + step * 0.075))) for c in color) + (255,)
        draw.ellipse([(x - shift - radius * part) * S, (y - shift * 1.3 - radius * part) * S,
                      (x - shift + radius * part) * S, (y - shift * 1.3 + radius * part) * S], fill=fill)


def lamp(image, x, y, radius, color):
    ball(image, x, y, radius + 1.3, (150, 150, 154))
    glow = Image.new("RGBA", image.size, (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse(scaled((x - radius * 1.7, y - radius * 1.7, x + radius * 1.7, y + radius * 1.7)), fill=(*color, 150))
    image.alpha_composite(glow.filter(ImageFilter.GaussianBlur(radius * S * 0.7)))
    ball(image, x, y, radius, color)


def toggle(image, x, y):
    ball(image, x, y, 3, (140, 140, 144))
    ImageDraw.Draw(image).line(scaled((x, y, x + 0.6, y - 5.4)), fill=(222, 222, 226, 255), width=int(1.9 * S))


def screw(image, x, y, radius=1.7):
    ball(image, x, y, radius, (150, 150, 154))
    ImageDraw.Draw(image).line(scaled((x - radius * 0.7, y - radius * 0.4, x + radius * 0.7, y + radius * 0.4)), fill=(34, 34, 36, 255), width=2)


def stomp(image, x, y, radius=8.0):
    shadow(image, (x - radius, y - radius, x + radius, y + radius), radius, (0.8, 2.4), 1.4, 170)
    ball(image, x, y, radius, (128, 128, 132))
    corners = [((x + radius * 0.84 * np.cos(np.pi * i / 3)) * S, (y + radius * 0.84 * np.sin(np.pi * i / 3)) * S) for i in range(6)]
    ImageDraw.Draw(image).polygon(corners, fill=(176, 176, 181, 255), outline=(82, 82, 86, 255), width=2)
    ball(image, x, y, radius * 0.6, (176, 176, 180))


FONT_FOLDER = Path("C:/Windows/Fonts")
FONTS = {
    "script": "KaushanScript-Regular.ttf",
    "hand": "DancingScript-Bold.ttf",
    "brush": "BRUSHSCI.TTF",
    "serif": "georgiaz.ttf",
    "slab": "ROCKB.TTF",
    "wide": "ariblk.ttf",
    "tall": "impact.ttf",
    "plain": "bahnschrift.ttf",
}


def lettering(image, text, style, box, color, is_raised=True):
    """the name, as large as it fits in the box and centered in it"""
    left, top, right, bottom = scaled(box)
    size = bottom - top
    while True:
        font = ImageFont.truetype(str(FONT_FOLDER / FONTS[style]), size)
        ink = font.getbbox(text)
        if (ink[2] - ink[0] <= right - left) and (ink[3] - ink[1] <= bottom - top):
            break
        size -= 2
    x = (left + right - ink[2] - ink[0]) / 2
    y = (top + bottom - ink[3] - ink[1]) / 2
    draw = ImageDraw.Draw(image)
    if is_raised:
        layer = Image.new("RGBA", image.size, (0, 0, 0, 0))
        ImageDraw.Draw(layer).text((x + 3, y + 5), text, font=font, fill=(0, 0, 0, 220))
        image.alpha_composite(layer.filter(ImageFilter.GaussianBlur(2)))
        draw.text((x + 1, y + 2), text, font=font, fill=shade(color, 0.45))
    draw.text((x, y), text, font=font, fill=shade(color, 1))


def shade(color, factor):
    return tuple(int(min(255, c * factor)) for c in color) + (255,)
