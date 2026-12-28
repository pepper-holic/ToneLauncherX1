"""Builds the manual in Korean and English:  python manual/build.py
Needs Chrome, the Pretendard font, Node.js and its package playwright.
The pictures come from "simulator.exe --manual DIR", with --english for the English ones, and from web_shots.js."""
import re
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

FOLDER = Path(__file__).parent
VERSION = re.search(r'PROJECT_VER "([^"]+)"', (FOLDER.parent / "source" / "CMakeLists.txt").read_text(encoding="utf-8"))[1]


@dataclass(frozen=True)
class Manual:
    language: str
    name: str
    title: str
    date: str
    switch: str
    pages: str
    images: str
    output: str


MANUALS = (
    Manual("ko", "톤발사대X1", "사용 설명서", "2026년 12월", "스위치", "korean", "images", "톤발사대X1_사용설명서.pdf"),
    Manual("en", "Tone Launcher X1", "User Manual", "December 2026", "switch", "english", "images_english", "ToneLauncherX1_Manual.pdf"),
)


# from the table of the ToneX pedals in MidiCommands.md
SWITCH_VALUE = "On: 127, Off: 0"
PLAIN_VALUES = ("0-127", "Value Not used", "Value not used")
MIDI_COLUMNS = 3
LCD_WIDTH = 800
LCD_HEIGHT = 480


def create_midi_table(manual):
    text = (FOLDER.parent / "MidiCommands.md").read_text(encoding="utf-8")
    rows = [[cell.strip() for cell in line.strip("| ").split("|")] for line in text.splitlines() if re.match(r"\| .*\| [\d, ]+\|", line)]
    rows = [row for row in rows if "not supported" not in row[2].lower()]
    rows.sort(key=lambda row: int(row[1].split(",")[0]))
    cells = []
    for name, number, value in rows:
        note = manual.switch if value == SWITCH_VALUE else "" if value in PLAIN_VALUES else value
        cells.append(f'<tr><td>{number}</td><td>{name}{f"<small>{note}</small>" if note else ""}</td></tr>')
    size = -(-len(cells) // MIDI_COLUMNS)
    columns = [f'<table>{"".join(cells[start:start + size])}</table>' for start in range(0, len(cells), size)]
    return f'<div class="midi">{"".join(columns)}</div>'


# {{tap X Y WIDTH HEIGHT|WHAT TO DO}} in pixels of the LCD: only this part of the picture stays bright
def create_tap(match):
    x, y, width, height = map(int, match[1].split())
    box = (f"left:{x / LCD_WIDTH:.2%};top:{y / LCD_HEIGHT:.2%};width:{width / LCD_WIDTH:.2%};height:{height / LCD_HEIGHT:.2%}")
    side = "above" if y > LCD_HEIGHT / 4 else "below"
    end = " end" if x + width / 2 > LCD_WIDTH * 2 / 3 else " middle" if x + width / 2 > LCD_WIDTH / 3 else ""
    return f'<b class="tap" style="{box}"><span class="{side}{end}">{match[2]}</span></b>'


def read_pages(manual):
    text = "".join(path.read_text(encoding="utf-8") for path in sorted((FOLDER / manual.pages).glob("pages_*.html")))
    text = text.replace('src="images/', f'src="{manual.images}/').replace("{{VERSION}}", VERSION).replace("{{DATE}}", manual.date)
    text = text.replace("{{MIDI_TABLE}}", create_midi_table(manual))
    text = re.sub(r"\{\{tap ([\d ]+)\|(.*?)\}\}", create_tap, text)
    return re.findall(r"<section.*?</section>", text, re.S)


def get_attribute(page, name):
    match = re.search(rf'^<section[^>]*\b{name}="([^"]*)"', page)
    return match and match.group(1)


def create_contents(pages):
    lines = []
    for number, page in enumerate(pages, 1):
        if part := get_attribute(page, "data-part"):
            lines.append(f'<li class="part">{part}</li>')
        if title := get_attribute(page, "data-title"):
            lines.append(f'<li><a href="#p{number}">{title}</a>{number}</li>')
    return f'<ul class="toc">{"".join(lines)}</ul>'


def number_page(page, number, manual):
    if 'class="page cover"' in page:
        return page
    footer = f"<footer><span>{manual.name} {manual.title}</span><span>{number}</span></footer></section>"
    return page.replace("<section", f'<section id="p{number}"', 1).replace("</section>", footer)


def create_html(manual):
    pages = read_pages(manual)
    contents = create_contents(pages)
    body = "".join(number_page(page, number, manual) for number, page in enumerate(pages, 1))
    return (f'<!doctype html><html lang="{manual.language}"><meta charset="utf-8"><title>{manual.name} {manual.title}</title>'
            f'<link rel="stylesheet" href="style.css">{body.replace("{{CONTENTS}}", contents)}</html>')


def print_manual(manual):
    html = FOLDER / "manual.html"
    html.write_text(create_html(manual), encoding="utf-8")
    try:
        return subprocess.run(["node", FOLDER / "print.js", html, FOLDER / manual.output]).returncode
    finally:
        html.unlink()


def main():
    sys.exit(max([print_manual(manual) for manual in MANUALS]))


if __name__ == "__main__":
    main()
