"""Preview of all skins: python sheet.py picture.png"""
import sys

from PIL import Image, ImageDraw

import amps
import pedals


def main():
    sheet = Image.new("RGB", (5 * 410, 6 * 158 + 3 * 158), (24, 28, 26))
    draw = ImageDraw.Draw(sheet)
    pictures = [(n, amps.draw(a)) for n, a in amps.AMPS.items()]
    for index, (name, picture) in enumerate(pictures):
        x, y = index % 5 * 410 + 6, index // 5 * 158 + 4
        sheet.paste(picture, (x, y), picture)
        draw.text((x + 4, y + 136), name, fill=(170, 170, 170))
    for index, (name, pedal) in enumerate(pedals.PEDALS.items()):
        picture = pedals.draw(pedal)
        x, y = index % 12 * 170 + 4, (6 + index // 12) * 158 + 4
        sheet.paste(picture, (x, y), picture)
        draw.text((x + 4, y + 136), name, fill=(170, 170, 170))
    sheet.save(sys.argv[1])


if __name__ == "__main__":
    main()
