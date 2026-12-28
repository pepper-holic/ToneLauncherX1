"""Pictures of three microphones for generate.py. They show no real product."""
import numpy as np
from PIL import Image

SCALE = 4
AXIS_ANGLE = 34.3  # degrees, the way out of the speaker on the screen


def grid(width, height):
    """positions from the middle, in pixels of the finished picture"""
    y, x = np.mgrid[0:height * SCALE, 0:width * SCALE]
    return (x + 0.5) / SCALE - width / 2, (y + 0.5) / SCALE - height / 2


def round_box(x, y, half_width, top, bottom, radius):
    """distance to the edge, below 0 is inside"""
    dx = np.abs(x) - half_width + radius
    dy = np.abs(y - (top + bottom) / 2) - (bottom - top) / 2 + radius
    return np.hypot(np.maximum(dx, 0), np.maximum(dy, 0)) + np.minimum(np.maximum(dx, dy), 0) - radius


def cylinder(position, dark, light):
    """light on a round metal body, position is -1 to 1 across it. The lamp is at the upper left"""
    level = dark + (light - dark) * np.exp(-((position + 0.42) / 0.3) ** 2)
    level = level + (light - dark) * 0.3 * np.exp(-((position - 0.78) / 0.12) ** 2)
    return level * np.clip(1.25 - 0.55 * np.abs(position) ** 4, 0, 1)


def paint(image, mask, level, tint=(1, 1, 1)):
    for channel in range(3):
        image[..., channel] = np.where(mask, np.clip(level * tint[channel], 0, 255), image[..., channel])
    image[..., 3] = np.where(mask, 255, image[..., 3])


def finish(image):
    # colors of transparent pixels must not shine through at the edges
    alpha = image[..., 3:] / 255
    small = lambda values: np.stack([np.asarray(Image.fromarray(values[..., i].astype(np.float32)).resize(
        (values.shape[1] // SCALE, values.shape[0] // SCALE), Image.BOX)) for i in range(values.shape[2])], -1)
    weight = small(alpha)
    color = small(image[..., :3] * alpha) / np.maximum(weight, 1e-3)
    return Image.fromarray(np.clip(np.concatenate([color, weight * 255], -1), 0, 255).astype(np.uint8), "RGBA")


GOLD = (1.0, 0.80, 0.46)
COOL = (0.95, 0.98, 1.06)


def mesh(x, y, size):
    """woven wire: 1 on a wire, 0 in a hole"""
    a = np.abs(np.sin((x + y) * np.pi / size))
    b = np.abs(np.sin((x - y) * np.pi / size))
    return np.clip(np.minimum(a, b) * -2.4 + 1.25, 0, 1)


def condenser():
    """large flat one with a wire grille"""
    width, height = 66, 112
    x, y = grid(width, height)
    image = np.zeros(x.shape + (4,))
    half = np.where(y > 6, 29 - 7 * np.clip((y - 6) / 44, 0, 1) ** 1.4, 29)
    across = x / half
    shape = round_box(x * 29 / half, y, 29, -54, 48, 13)

    paint(image, round_box(x, y, 9, 40, 56, 2) < 0, cylinder(x / 9, 60, 215), COOL)
    paint(image, shape < 0, cylinder(across, 20, 92), COOL)

    window = round_box(x, y, 24, -49, 1, 10)
    paint(image, window < 2.2, cylinder(across, 105, 245), COOL)
    capsule = np.hypot(x / 15, (y + 24) / 17)
    behind = np.where(capsule < 1, 120 - 50 * capsule, 16)
    wires = mesh(x, y, 4.2)
    level = behind * (1 - wires) + cylinder(across, 105, 250) * wires
    paint(image, window < 0, level)
    gold = (window < 0) & (capsule < 1) & (wires < 0.5)
    paint(image, gold, level, GOLD)
    paint(image, (window < 0) & (np.abs(x) < 1.6), cylinder(across, 120, 250), COOL)
    paint(image, (window < 0) & (window > -2), level * 0.55)

    paint(image, (shape < 0) & (np.abs(y - 8) < 2.2), cylinder(across, 95, 255), GOLD)
    paint(image, round_box(x, y, 9, 18, 24, 3) < 0, np.full_like(x, 12))
    paint(image, round_box(x + 4, y, 4, 19, 23, 2) < 0, np.full_like(x, 205))
    paint(image, (shape < 0) & (shape > -1.2), np.full_like(x, 12))
    return finish(image)


def ribbon():
    """slim metal tube with slots"""
    width, height = 48, 112
    x, y = grid(width, height)
    image = np.zeros(x.shape + (4,))
    half = np.where(y > 22, 20 - 9 * np.clip((y - 22) / 22, 0, 1), 20)
    across = x / half
    shape = round_box(x * 20 / half, y, 20, -54, 46, 15)
    metal = cylinder(across, 78, 250)

    paint(image, round_box(x, y, 7, 42, 56, 2) < 0, cylinder(x / 7, 40, 170), COOL)
    paint(image, shape < 0, metal, COOL)
    # rounder at the top
    paint(image, (shape < 0) & (y < -42), metal * (1 - 0.35 * np.clip((-42 - y) / 12, 0, 1)), COOL)

    # the slots get narrower to the sides, as they are on a tube
    turned = np.arcsin(np.clip(across, -1, 1))
    column = np.abs((turned / 0.40 + 50.5) % 1 - 0.5) * 2
    row = (y + 42) / 13
    slot = (np.abs(turned) < 1.0) & (row > 0) & (row < 4) & (column < 0.50) & (np.abs(row % 1 - 0.5) < 0.40)
    paint(image, slot, 14 + 26 * np.clip(row % 1 - 0.5, 0, 1), GOLD)
    lip = (np.abs(turned) < 1.0) & (row > 0) & (row < 4) & (column >= 0.50) & (column < 0.66) & (np.abs(row % 1 - 0.5) < 0.42)
    paint(image, lip, metal * 0.72, COOL)

    for ring in (-45.5, 13.5, 21):
        paint(image, (shape < 0) & (np.abs(y - ring) < 1.5), cylinder(across, 95, 255), GOLD)
    paint(image, (shape < 0) & (shape > -1.1), np.full_like(x, 22))
    return finish(image)


def dynamic():
    """stage microphone, lies with its head to the speaker at the upper right"""
    width, height = 116, 92
    screen_x, screen_y = grid(width, height)
    angle = np.radians(AXIS_ANGLE)
    along = -screen_x * np.cos(angle) + screen_y * np.sin(angle)  # 0 in the middle, the head at -56
    side = -screen_x * np.sin(angle) - screen_y * np.cos(angle)
    side = -side  # above is negative, where the light is
    image = np.zeros(side.shape + (4,))
    half = np.interp(along, [-56, -52, -28, -25, -20, 34, 44, 54], [13, 16, 17, 17, 13.5, 11, 9.5, 9.5])
    across = side / half
    body = (np.abs(side) < half) & (along > -56) & (along < 54)

    paint(image, body, cylinder(across, 26, 135), COOL)
    paint(image, body & (along > 42), cylinder(across, 85, 235), COOL)
    paint(image, body & (np.abs(along - 42) < 1), np.full_like(side, 12))

    # the head: a cap with ribs and a wire front
    ribs = 0.72 + 0.28 * np.cos(np.arcsin(np.clip(across, -1, 1)) * 22)
    paint(image, body & (along < -25), cylinder(across, 40, 170) * ribs)
    front = body & (along < -42)
    wires = mesh(along, side, 4.0)
    paint(image, front, 24 * (1 - wires) + cylinder(across, 105, 250) * wires, COOL)
    paint(image, body & (np.abs(along + 42) < 1.3), cylinder(across, 85, 250), COOL)
    paint(image, body & (np.abs(along + 24) < 2), cylinder(across, 90, 255), GOLD)
    paint(image, body & (np.abs(side) > half - 1.1), np.full_like(side, 14))
    return finish(image)


def microphones():
    return {"mic_condenser": condenser(), "mic_dynamic": dynamic(), "mic_ribbon": ribbon()}


if __name__ == "__main__":
    import sys
    preview = Image.new("RGB", (900, 380), (92, 74, 46))
    left = 20
    for picture in microphones().values():
        large = picture.resize((picture.width * 3, picture.height * 3), Image.LANCZOS)
        preview.paste(large, (left, 20), large)
        preview.paste(picture, (left + large.width - 10, 260), picture)
        left += large.width + 60
    preview.save(sys.argv[1])
