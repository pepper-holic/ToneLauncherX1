"""Makes the LVGL fonts of the Korean UI.

  npm install lv_font_conv
  python generate.py Pretendard-SemiBold.otf node_modules/lv_font_conv/lv_font_conv.js
"""
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).parent
EXTRA_SYMBOLS = "★☆"
# the keys of the Korean keyboard
KEY_LETTERS = "".join(chr(code) for code in range(0x3131, 0x3164))
# preset names can have accents, (R), (TM), and the quotes and dashes of a word processor
NAME_RANGE = "0x20-0x7E,0xA1-0xAC,0xAE-0xFF,0x2013-0x2014,0x2018-0x2019,0x201C-0x201D,0x2022,0x2026,0x2122"
# of lv_font_montserrat_24, which draws the icons. Otherwise the tails of g and p are cut off
METRICS = {24: (27, 5), 20: (22, 4)}
# the notes are shown in this size, and can have any common letter
NOTE_SIZE = 20
# only English, for names and values
LATIN_METRICS = {16: (19, 4), 30: (34, 7), 34: (38, 7), 48: (53, 10)}
ICON_SIZE = 34


def convert(converter, ttf, name, size, bpp, options):
    subprocess.run(
        ["node", converter, "--font", ttf, "--size", str(size), "--bpp", str(bpp), "--format", "lvgl", "--no-compress",
         "--lv-include", "lvgl.h", "--lv-font-name", name, "-o", str(HERE / f"{name}.c"), *options],
        check=True)
    # the converter writes its command line, which holds local paths
    path = HERE / f"{name}.c"
    text = re.sub(r"^ \* Opts:.*\n", "", path.read_text(encoding="utf-8"), flags=re.M)
    path.write_text(text, encoding="utf-8", newline="\n")


def set_metrics(name, line_height, base_line):
    path = HERE / f"{name}.c"
    text = path.read_text(encoding="utf-8")
    lowest = min(int(value) for value in re.findall(r"\.ofs_y = (-?\d+)", text))
    print(f"{name}: lowest pixel {lowest}, base line {base_line}")
    text = re.sub(r"\.line_height = \d+", f".line_height = {line_height}", text)
    text = re.sub(r"\.base_line = \d+", f".base_line = {base_line}", text)
    path.write_text(text, encoding="utf-8", newline="\n")


def get_common_letters():
    """The 2350 letters of KS X 1001."""
    return "".join(bytes([row, column]).decode("euc-kr") for row in range(0xB0, 0xC9) for column in range(0xA1, 0xFF))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    ttf, converter = sys.argv[1:]
    source = "".join(path.read_text(encoding="utf-8") for path in sorted(HERE.parent.glob("display_*.c")))
    used = set(re.findall("[가-힣]", source))

    for size, (line_height, base_line) in METRICS.items():
        name = f"ui_font_korean_{size}"
        letters = used | set(get_common_letters()) if size == NOTE_SIZE else used
        symbols = "".join(sorted(letters)) + EXTRA_SYMBOLS + (KEY_LETTERS if size == NOTE_SIZE else "")
        convert(converter, ttf, name, size, 4, ["--range", NAME_RANGE, "--symbols", symbols, "--lv-fallback", f"lv_font_montserrat_{size}"])
        set_metrics(name, line_height, base_line)

    for size, (line_height, base_line) in LATIN_METRICS.items():
        name = f"ui_font_{size}"
        icons = ["--lv-fallback", f"lv_font_montserrat_{size}"] if size == ICON_SIZE else []
        convert(converter, ttf, name, size, 4, ["--range", NAME_RANGE, *icons])
        set_metrics(name, line_height, base_line)

    convert(converter, ttf, "ui_font_digits_160", 160, 2, ["--range", "0x30-0x39"])


if __name__ == "__main__":
    main()
