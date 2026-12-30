"""Draws all skins and writes them everywhere they are used.

Usage: python generate.py [name ...], such as python generate.py jtm mezza
With names only those pictures are drawn again. The others keep the fonts they were drawn with.
Needs numpy, Pillow and the fonts listed in parts.py (Windows). The names on the skins are made up.
"""
import base64
import io
import re
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

import amps
import pedals

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "16bit"))
from build_skins import MERGED

ROOT = Path(__file__).resolve().parents[3]
BINARIES = ROOT / "source" / "skin_images"
WORKERS = 4
MAX_FILES = 255
TRUE_COLOR_ALPHA = 5

# names in the EEZ Studio projects, in the order of the enum in control.h
PROJECT_NAMES = """jcm silverface tonexampblack 5150 ampegchrome fendertweedbig fenderhotrod mesaboogiedual elegantblue
modernwhiteplexi rolandjazz orangeor120 modernblackplexi fendertwin ba500 mesamarkwood mesamarkv jtm jbdumble1 jetcity ac30
evh tonexampred friedmann supro diezel whitemodern woodamp""".split()
PEDAL_PROJECT_NAMES = """bigmuff bossblack bosssilver bossyellow fuzzred fuzzsilver ibanezblue ibanezdarkblue ibanezgreen
ibanezred klongold lifepedal morningglory mxrdoubleblack mxrdoublered mxrsingleblack mxrsinglegold mxrsinglegreen
mxrsingleorange mxrsinglewhite mxrsingleyellow ratyellow""".split()

C_FILE = """// made by skin_images/generator/generate.py, don't edit
#if defined(LV_LVGL_H_INCLUDE_SIMPLE) || __has_include("lvgl.h")
    #include "lvgl.h"
#else
    #include "lvgl/lvgl.h"
#endif

#if LV_COLOR_DEPTH != 16
    #error "only for 16 bit colors"
#endif

const LV_ATTRIBUTE_MEM_ALIGN LV_ATTRIBUTE_LARGE_CONST uint8_t img_{name}_map[] = {{
#if LV_COLOR_16_SWAP == 0
{normal}
#else
{swapped}
#endif
}};

const lv_img_dsc_t img_{name} = {{
  .header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA,
  .header.always_zero = 0,
  .header.reserved = 0,
  .header.w = {width},
  .header.h = {height},
  .data_size = {pixels} * LV_IMG_PX_SIZE_ALPHA_BYTE,
  .data = img_{name}_map,
}};
"""


def draw(job):
    kind, name = job
    if kind == "amp":
        return amps.draw(amps.AMPS[name])
    if kind == "more":
        return amps.draw(amps.MORE_AMPS[name])
    if kind == "more pedal":
        return pedals.draw(pedals.MORE_PEDALS[name])
    return pedals.draw(pedals.PEDALS[name])


def pixel_bytes(image, is_swapped):
    pixels = np.asarray(image, int)
    value = (pixels[..., 0] >> 3) << 11 | (pixels[..., 1] >> 2) << 5 | pixels[..., 2] >> 3
    pair = [value & 0xFF, value >> 8]
    if is_swapped:
        pair.reverse()
    return np.stack([*pair, pixels[..., 3]], -1).astype(np.uint8).tobytes()


def binary(image, is_swapped):
    header = TRUE_COLOR_ALPHA | image.width << 10 | image.height << 21
    return header.to_bytes(4, "little") + pixel_bytes(image, is_swapped)


def write_binary(short, image):
    if f"{short}.bin" not in MERGED:
        (BINARIES / "16bit" / f"{short}.bin").write_bytes(binary(image, False))


def numbers(data):
    return "\n".join(",".join(map(str, data[i:i + 96])) + "," for i in range(0, len(data), 96))


def c_file(name, image):
    return C_FILE.format(name=name, normal=numbers(pixel_bytes(image, False)), swapped=numbers(pixel_bytes(image, True)),
                         width=image.width, height=image.height, pixels=image.width * image.height)


def png(image):
    buffer = io.BytesIO()
    image.save(buffer, "PNG", optimize=True)
    return buffer.getvalue()


def write_projects(pictures):
    """the EEZ Studio projects hold their own copy of the pictures"""
    for project in ROOT.glob("ui_design_*/*.eez-project"):
        text = project.read_bytes().decode("utf-8")
        if "skin_jcm" not in text:
            continue
        for name, data in pictures.items():
            pattern = re.compile(r'("name": "' + name + r'",\s*"image": "data:image/png;base64,)[^"]*')
            text, count = pattern.subn(lambda match: match[1] + base64.b64encode(data).decode(), text)
            if count == 0:
                print(f"{project.name} has no {name}")
        project.write_bytes(text.encode("utf-8"))


def replace_existing(folder, file_name, data):
    path = folder / file_name
    if path.exists():
        path.write_bytes(data)


def build_container(folder, max_files):
    subprocess.run([sys.executable, "build_skins.py", "--max-files", str(max_files)], cwd=BINARIES / folder, check=True, stdout=subprocess.DEVNULL)
    return BINARIES / folder / "skins.bin"


def draw_some(names):
    """only the .bin files, the EEZ Studio projects keep theirs"""
    kinds = {"amp": amps.AMPS, "more": amps.MORE_AMPS, "pedal": pedals.PEDALS, "more pedal": pedals.MORE_PEDALS}
    jobs = [(kind, name) for name in names for kind, skins in kinds.items() if name in skins]
    if len(jobs) != len(names):
        sys.exit("there is no picture with one of these names")
    for job in jobs:
        write_binary(job[1], draw(job))
    build_container("16bit", MAX_FILES)


def main():
    jobs = [("amp", name) for name in amps.AMPS] + [("pedal", name) for name in pedals.PEDALS]
    project_names = [f"skin_{n}" for n in PROJECT_NAMES] + [f"pskin_{n}" for n in PEDAL_PROJECT_NAMES]
    if len(jobs) != len(project_names):
        sys.exit("a skin has no name in the EEZ Studio projects")

    if sys.argv[1:]:
        draw_some(sys.argv[1:])
        return

    with ProcessPoolExecutor(WORKERS) as pool:
        images = list(pool.map(draw, jobs))
        more_jobs = [("more", name) for name in amps.MORE_AMPS] + [("more pedal", name) for name in pedals.MORE_PEDALS]
        more = list(pool.map(draw, more_jobs))

    pictures = {}
    for (_, short), name, image in zip(jobs, project_names, images):
        data = png(image)
        pictures[name] = data
        write_binary(short, image)
        code = c_file(name, image).encode()
        for folder in [*ROOT.glob("source/main/ui_generated_*")]:
            replace_existing(folder, f"ui_image_{name}.c", code)
        for folder in ROOT.glob("ui_design_*/assets"):
            replace_existing(folder, f"{name}.png", data)

    for (_, short), image in zip(more_jobs, more):
        write_binary(short, image)

    write_projects(pictures)
    build_container("16bit", MAX_FILES)


if __name__ == "__main__":
    main()
