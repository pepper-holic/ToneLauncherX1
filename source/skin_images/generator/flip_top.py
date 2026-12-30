"""An amp that stands open on its cabinet: transformers and tubes on a metal chassis, the knobs below them"""
from PIL import Image, ImageDraw, ImageFilter

import parts
from parts import S

SILVER, BLACK = (204, 207, 212), (34, 35, 38)
GLOW = (255, 150, 50)


def transformer(image, left, width, top, bottom):
    box = (left, top, left + width, bottom)
    parts.shadow(image, box, 2, (1, 2), 1.5, 170)
    parts.place(image, lambda size: parts.hammered(size, (46, 47, 51)), box, 2)
    parts.edge(image, box, 2, 170, 180, 1.4)
    # the edge of the iron core
    for y in range(int(top) + 12, int(bottom) - 6, 3):
        ImageDraw.Draw(image).line(parts.scaled((left + 3, y, left + width - 3, y)), fill=(24, 24, 27, 255), width=S // 2)
    for x in (left + 5, left + width - 5):
        parts.screw(image, x, top + 5)


def tube(image, middle, top, bottom, half=8):
    light = Image.new("RGBA", image.size, (0, 0, 0, 0))
    ImageDraw.Draw(light).ellipse(parts.scaled((middle - half, top + 12, middle + half, bottom - 4)), fill=(*GLOW, 200))
    image.alpha_composite(light.filter(ImageFilter.GaussianBlur(5 * S)))
    glass = Image.new("RGBA", image.size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(glass)
    draw.rounded_rectangle(parts.scaled((middle - half, top, middle + half, bottom)), half * S, fill=(150, 160, 172, 90), outline=(214, 222, 232, 190), width=S // 2)
    draw.rectangle(parts.scaled((middle - 4, top + 12, middle + 4, bottom - 6)), fill=(92, 92, 98, 255))
    draw.rectangle(parts.scaled((middle - 1.3, top + 14, middle + 1.3, bottom - 8)), fill=(*GLOW, 255))
    draw.line(parts.scaled((middle - half + 3, top + 7, middle - half + 3, bottom - 8)), fill=(255, 255, 255, 150), width=S)
    image.alpha_composite(glass)
    parts.place(image, lambda size: parts.paint(size, (26, 26, 28)), (middle - half, bottom - 4, middle + half, bottom + 2), 1)


def draw(amp, size):
    image = Image.new("RGBA", (size[0] * S, size[1] * S), (0, 0, 0, 0))
    center = size[0] / 2
    left, right = center - amp.width / 2, center + amp.width / 2
    chassis = (left + 16, 54, right - 16, 86)

    for middle in (center - 22, center, center + 22, center + 44):
        tube(image, middle, 13, 53)
    transformer(image, chassis[0] + 10, 54, 8, 55)
    transformer(image, chassis[2] - 60, 50, 14, 55)

    parts.shadow(image, chassis, 2, (0, 2), 1.6, 190)
    parts.place(image, lambda area: parts.brushed(area, amp.panel), chassis, 2)
    parts.edge(image, chassis, 2, 170, 170, 1.4)
    middle = (chassis[1] + chassis[3]) / 2
    parts.lamp(image, chassis[2] - 14, middle, 3.4, amp.lamp)
    parts.toggle(image, chassis[2] - 30, middle + 1)
    for x in (chassis[0] + 12, chassis[0] + 25):
        parts.ball(image, x, middle, 4.6, (168, 168, 172))
        parts.ball(image, x, middle, 2.5, (26, 26, 28))
    start, end = chassis[0] + 52, chassis[2] - 56
    for index in range(amp.knobs):
        parts.put_knob(image, start + (end - start) * index / (amp.knobs - 1), middle, 19, amp.knob, ((index * 5) % 7 - 3) * 0.33, (36, 30, 24))

    cabinet = (left, 87, right, 128)
    parts.shadow(image, cabinet, 3, (0, 2.5), 1.6, 190)
    parts.place(image, lambda area: parts.tolex(area, amp.shell), cabinet, 3)
    parts.edge(image, cabinet, 3, 130, 190, 1.6)
    cloth = (left + 9, 94, right - 9, 128)
    parts.place(image, lambda area: parts.GRILLES[amp.grille](area, amp.cloth, amp.thread), cloth, 1)
    parts.edge(image, cloth, 1, 70, 210, 1.4, is_raised=False)
    parts.lettering(image, amp.name, amp.letters, (center - 78, 98, center + 78, 125), amp.ink)
    return image.resize(size, Image.LANCZOS)
