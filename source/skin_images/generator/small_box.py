"""A flat metal box without cloth and handle: two rows of knobs and lit sliders, the name on its lid"""
from PIL import Image, ImageDraw, ImageFilter

import layouts
import parts
from parts import S


def draw_lid(image, amp, left, right):
    top, bottom = 12, 58
    lid = Image.new("RGBA", image.size, (0, 0, 0, 0))
    parts.place(lid, lambda size: parts.brushed(size, tuple(int(part * 0.72) for part in amp.shell)), (left, top, right, bottom + 6), 9)
    mask = Image.new("L", image.size, 0)
    ImageDraw.Draw(mask).polygon(parts.scaled((left + 20, top, right - 20, top, right, bottom + 6, left, bottom + 6)), fill=255)
    empty = Image.new("RGBA", image.size, (0, 0, 0, 0))
    image.alpha_composite(Image.composite(lid, empty, mask.filter(ImageFilter.GaussianBlur(S / 2))))
    middle = (left + right) / 2
    parts.lettering(image, amp.name, amp.letters, (middle - 105, top + 6, middle + 105, bottom - 7), amp.ink)


def draw(amp, size):
    image = Image.new("RGBA", (size[0] * S, size[1] * S), (0, 0, 0, 0))
    left, right = (size[0] - amp.width) / 2, (size[0] + amp.width) / 2
    front = (left, 56, right, 124)

    draw_lid(image, amp, left, right)
    parts.shadow(image, front, 9, (0, 2.5), 1.6, 190)
    parts.place(image, lambda area: parts.brushed(area, amp.panel), front, 9)
    parts.edge(image, front, 9, 200, 170, 1.6)

    parts.ball(image, left + 26, 80, 9, (120, 122, 126))
    parts.ball(image, left + 26, 80, 5.5, (22, 22, 24))
    for x in (left + 19, left + 33):
        parts.toggle(image, x, 106)
    for index in range(3):
        parts.put_knob(image, left + 66 + index * 32, 74, 24, amp.knob, (index - 1) * 0.5, amp.ink)
        parts.put_knob(image, left + 82 + index * 32, 105, 24, amp.knob, (1 - index) * 0.4, amp.ink)
    layouts.draw_sliders(image, right - 138, right - 62, 68, 112, 6, layouts.BLUE)
    parts.put_knob(image, right - 30, 98, 28, amp.knob, 0.3, amp.ink)
    parts.lamp(image, right - 30, 71, 3.4, amp.lamp)
    return image.resize(size, Image.LANCZOS)
