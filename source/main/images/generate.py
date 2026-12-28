"""Draws the amplifier look of the 800x480 UI and writes ui_images.c.

Usage: python generate.py [preview directory]
Needs numpy and Pillow. All pictures are made here, nothing is copied from a product.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

from microphones import microphones

SCALE = 4
KNOB_SIZE = 297
TILE = 96
CLOTH_HEIGHT = 88
LAMP = 54
STOMP = 76
TOGGLE = 40
SCREW = 16


def noise(height, width, blur, seed):
    """seamless noise, -1 to 1"""
    values = np.random.default_rng(seed).random((height, width)) * 255
    image = Image.fromarray(np.tile(values, (3, 3)).astype(np.uint8)).filter(ImageFilter.GaussianBlur(blur))
    middle = np.asarray(image, float)[height:2 * height, width:2 * width]
    middle = middle - middle.mean()
    return middle / np.abs(middle).max()


def leather():
    grain = noise(TILE, TILE, 1.3, 1)
    slope = grain - np.roll(np.roll(grain, 1, 0), 1, 1)
    level = np.clip(25 + 9 * grain + 16 * slope, 6, 62)
    # steps of the 5 bit colors, otherwise dark grey turns greenish
    level = np.floor(level / 8 + np.random.default_rng(4).random(level.shape)) * 8
    return Image.fromarray(np.stack([level] * 3, -1).astype(np.uint8))


def cloth():
    image = Image.new("RGB", (TILE, CLOTH_HEIGHT), (10, 10, 11))
    draw = ImageDraw.Draw(image)
    for row in range(CLOTH_HEIGHT // 4):
        for column in range(TILE // 12):
            left = column * 12 + (row % 2) * 6
            for x in range(left, left + 8):
                edge = min(x - left, left + 7 - x)
                shade = 0.72 + 0.1 * min(edge, 3)
                for y, light in ((0, 1.0), (1, 0.94), (2, 0.74)):
                    draw.point((x % TILE, row * 4 + y), tuple(int(c * shade * light) for c in (74, 71, 68)))
    texture = 1 + 0.12 * noise(CLOTH_HEIGHT, TILE, 0.7, 2)[..., None]
    return Image.fromarray(np.clip(np.asarray(image) * texture, 0, 255).astype(np.uint8))


def knob():
    """grey levels only. The round edge is cut at runtime, for every size"""
    size = KNOB_SIZE * 3
    y, x = (np.mgrid[0:size, 0:size] - (size - 1) / 2) / (size / 2)
    radius = np.hypot(x, y)
    angle = np.arctan2(y, x)
    light = (-x - y) / np.maximum(radius, 1e-6) / 1.4142

    level = 34 - 24 * radius + 26 * np.clip(1 - np.hypot(x + 0.35, y + 0.5) / 1.1, 0, 1)
    level = np.where(radius > 0.955, 34 + 40 * light, level)
    knurl = (radius > 0.68) & (radius < 0.84)
    level = np.where(knurl, 24 + 26 * np.sin(angle * 60) + 22 * light, level)

    grain = np.random.default_rng(3).random(720)
    rings = grain[(radius * 700).astype(int) % 720]
    metal = 158 + 62 * np.cos(2 * (angle + 2.3)) + 14 * (rings - 0.5)
    level = np.where(radius < 0.64, metal, level)
    level = np.where((radius >= 0.59) & (radius < 0.64), 150 + 85 * light, level)
    image = Image.fromarray(np.clip(level, 0, 255).astype(np.uint8))
    return image.resize((KNOB_SIZE, KNOB_SIZE), Image.LANCZOS)


def canvas(size):
    return Image.new("RGBA", (size[0] * SCALE, size[1] * SCALE), (0, 0, 0, 0))


def shade(color, factor):
    return tuple(int(min(255, c * factor)) for c in color) + (255,)


def ball(draw, x, y, radius, color):
    for step in range(12):
        part = 1 - step / 12
        shift = radius * 0.35 * (1 - part)
        box = [(x - shift - radius * part) * SCALE, (y - shift - radius * part) * SCALE,
               (x - shift + radius * part) * SCALE, (y - shift + radius * part) * SCALE]
        draw.ellipse(box, fill=shade(color, 0.45 + step * 0.085))


def lamp(is_on):
    image = canvas((LAMP, LAMP))
    draw = ImageDraw.Draw(image)
    middle = LAMP / 2
    ball(draw, middle, middle, middle - 1, (165, 165, 168))
    draw.ellipse([7 * SCALE, 7 * SCALE, (LAMP - 7) * SCALE, (LAMP - 7) * SCALE], fill=(24, 12, 10, 255))
    ball(draw, middle, middle, middle - 9, (255, 52, 24) if is_on else (92, 28, 20))
    if is_on:
        glow = Image.new("RGBA", image.size, (0, 0, 0, 0))
        ImageDraw.Draw(glow).ellipse([15 * SCALE, 13 * SCALE, 31 * SCALE, 29 * SCALE], fill=(255, 226, 196, 235))
        image.alpha_composite(glow.filter(ImageFilter.GaussianBlur(4 * SCALE)))
    return image.resize((LAMP, LAMP), Image.LANCZOS)


def stomp_switch():
    image = canvas((STOMP, STOMP))
    draw = ImageDraw.Draw(image)
    middle = STOMP / 2
    draw.ellipse([5 * SCALE, 8 * SCALE, STOMP * SCALE - 1, STOMP * SCALE - 1], fill=(0, 0, 0, 90))
    ball(draw, middle - 1, middle - 1, middle - 4, (120, 120, 124))
    corners = [((middle - 1 + 27 * np.cos(np.pi * i / 3)) * SCALE, (middle - 1 + 27 * np.sin(np.pi * i / 3)) * SCALE) for i in range(6)]
    draw.polygon(corners, fill=(172, 172, 176, 255), outline=(84, 84, 88, 255), width=SCALE)
    ball(draw, middle - 1, middle - 1, 20, (150, 150, 154))
    ball(draw, middle - 1, middle - 1, 17, (188, 188, 192))
    return image.resize((STOMP, STOMP), Image.LANCZOS)


def toggle(is_right):
    """from above: a round washer, a nut, and a bat lever that leans to one side"""
    image = canvas((TOGGLE, TOGGLE))
    draw = ImageDraw.Draw(image)
    middle = TOGGLE / 2
    draw.ellipse([3 * SCALE, 5 * SCALE, TOGGLE * SCALE - 1, TOGGLE * SCALE - 1], fill=(0, 0, 0, 90))
    ball(draw, middle, middle, middle - 2, (118, 118, 122))
    corners = [((middle + 15 * np.cos(np.pi * i / 3)) * SCALE, (middle + 15 * np.sin(np.pi * i / 3)) * SCALE) for i in range(6)]
    draw.polygon(corners, fill=(170, 170, 174, 255), outline=(80, 80, 84, 255), width=SCALE)
    ball(draw, middle, middle, 8.5, (44, 44, 48))
    side = 1 if is_right else -1
    for step in range(25):
        part = step / 24
        ball(draw, middle + side * 13 * part, middle + 2, 3.5 + 3 * part, (70, 70, 74))
    for step in range(25):
        part = step / 24
        ball(draw, middle + side * 13 * part, middle, 3 + 3 * part, (218, 218, 222))
    return image.resize((TOGGLE, TOGGLE), Image.LANCZOS)


def screw():
    image = canvas((SCREW, SCREW))
    draw = ImageDraw.Draw(image)
    middle = SCREW / 2
    draw.ellipse([0, 0, SCREW * SCALE - 1, SCREW * SCALE - 1], fill=(0, 0, 0, 90))
    ball(draw, middle, middle, middle - 1.5, (140, 140, 144))
    for x, y in ((4, 1), (-1, 4)):
        draw.line([(middle - x) * SCALE, (middle - y) * SCALE, (middle + x) * SCALE, (middle + y) * SCALE], fill=(40, 40, 42, 255), width=7)
    return image.resize((SCREW, SCREW), Image.LANCZOS)


def rgb565(image):
    pixels = np.asarray(image.convert("RGBA"), int)
    value = (pixels[..., 0] >> 3) << 11 | (pixels[..., 1] >> 2) << 5 | pixels[..., 2] >> 3
    parts = [value & 0xFF, value >> 8]
    if image.mode == "RGBA":
        parts.append(pixels[..., 3])
    return np.stack(parts, -1).astype(np.uint8).tobytes()


def array(name, data):
    lines = [",".join(str(b) for b in data[i:i + 64]) + "," for i in range(0, len(data), 64)]
    return f"const uint8_t {name}[] = {{\n" + "\n".join(lines) + "\n};\n"


def main():
    pictures = {"leather": leather(), "cloth": cloth(), "lamp_on": lamp(True), "lamp_off": lamp(False),
                "stomp": stomp_switch(), "screw": screw(), "toggle_left": toggle(False), "toggle_right": toggle(True),
                **microphones()}

    code = ["// made by generate.py, don't edit\n#include \"ui_images.h\"\n", array("ui_knob_levels", knob().tobytes())]
    for name, image in pictures.items():
        code.append("static " + array(name + "_map", rgb565(image)))
        form = "LV_IMG_CF_TRUE_COLOR_ALPHA" if image.mode == "RGBA" else "LV_IMG_CF_TRUE_COLOR"
        code.append(f"const lv_img_dsc_t ui_img_{name} = {{.header.cf = {form}, .header.w = {image.width}, "
                    f".header.h = {image.height}, .data_size = sizeof({name}_map), .data = {name}_map}};\n")
    folder = Path(__file__).parent
    (folder / "ui_images.c").write_text("\n".join(code), encoding="utf-8", newline="\n")

    header = ["// made by generate.py, don't edit", "#ifndef _UI_IMAGES_H", "#define _UI_IMAGES_H", "", "#include \"lvgl.h\"", "",
              f"#define UI_KNOB_LEVELS_SIZE     {KNOB_SIZE}", "", "// grey levels of a square picture of a knob",
              "extern const uint8_t ui_knob_levels[];", ""]
    header += [f"extern const lv_img_dsc_t ui_img_{name};" for name in pictures] + ["", "#endif", ""]
    (folder / "ui_images.h").write_text("\n".join(header), encoding="utf-8", newline="\n")

    if len(sys.argv) > 1:
        for name, image in {**pictures, "knob": knob()}.items():
            image.save(Path(sys.argv[1]) / f"img_{name}.png")


if __name__ == "__main__":
    main()
