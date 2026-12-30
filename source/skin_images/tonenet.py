"""Rebuild the optional input data into a standalone firmware include, or score the matcher."""
import argparse
from collections import defaultdict
import csv
import json
import ctypes
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
MAIN = ROOT / "source/main"
DATA = ROOT / "FYI/ESP32_ToneNET"

FULL = ROOT / "FYI/03_most_liked_10000.csv"
SAMPLE = ROOT / "FYI/ToneNET_20261230/03_most_liked_1024.csv"

# In images.csv order. The first skin is the representative. Additional
# skins can be selected by an unambiguous original image ID in the sample.
FAMILIES = [
    "JCM JTM MODERNBLACKPLEXI MODERNWHITEPLEXI SILVERJUBILEE MARSHALLRED JBMARSHALLMK4", "FENDERTWIN SILVERFACE FENDERHOTROD JBFENDERTWIN",
    "5150 EVH", "JBDUMBLE1 DUMBLE JBDUMBLE2 JBDUMBLE3", "MESAMARKV MESAMARKWOOD", "AC30 AC30COPPER",
    "MESABOOGIEDUAL", "SOLDANO", "ENGL ENGLPOWERBALL", "FENDERTWEEDBIG BASSMAN53 FENDERTWEEDSMALL", "FRIEDMANN",
    "BA500 AMPEGCHROME", "ORANGEOR120", "DIEZEL", "MILKMAN", "BOGNER",
    "SUPRO", "ROLANDJAZZ", "ACOUSTIC", "JCM", "TRACE", "JCM",
    "MODERNBLACKPLEXI", "LONESTAR", "WHITEMODERN", "WHITEMODERN",
    "GALLIEN", "MEZZABARBA", "WOODAMP", "WHITEMODERN", "BA500",
    "WHITEMODERN", "JETCITY", "RACK", "HUGHES",
]


def rows(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.reader(stream))[1:]


def fnv(data):
    h = 2166136261
    for byte in data:
        h = ((h ^ byte) * 16777619) & 0xffffffff
    return h


def normalization_rules(records):
    # Share the non-ASCII rules with the firmware. Preserve unfamiliar letters
    # (including Korean) instead of accidentally stripping meaningful words.
    symbols = "®©™´‘’“”‐‑‒–—…·₴" + "\u00a0\u3000"
    rules = {c: "" for c in symbols}
    for row in records:
        for c in row[2]:
            if not c.isascii() and c.isalpha() and c.upper() != c.lower():
                rules[c.upper()] = c.lower()
    return rules


def normalize(title, rules):
    return "".join((c.lower() if c.isalnum() else "") if c.isascii() else rules.get(c, c)
                   for c in title).encode()


def split_catalog(catalog, records, rules):
    # Include unlisted titles and stomps when checking for ambiguous keys.
    groups = defaultdict(set)
    originals = {}
    for row in records:
        title = row[2]
        raw = fnv(title.encode())
        if originals.setdefault(raw, title) != title:
            raise ValueError("Raw title hash collision")
        key = normalize(title, rules)
        groups[fnv(key)].add((key, raw, row[5], row[6], catalog.get(raw)))
    if catalog.keys() - originals.keys():
        raise ValueError("Missing original ToneNET titles")

    normalized, exact = {}, {}
    for h, group in groups.items():
        mappings = {(key, kind, image, i) for key, _, kind, image, i in group}
        key, kind, _, i = next(iter(mappings))
        if len(mappings) == 1 and key and kind == "amp" and i:
            normalized[h] = i
        else:
            for _, raw, _, _, i in group:
                if i:
                    exact[raw] = i
    return normalized, exact


# Only trust a brand paired with a specific model. A brand alone can
# describe a cabinet or a reference tone rather than the captured amp.
MODELS = {
    "FRIEDMANN": ("friedman", "be 100|be 50|hbe|butterslax|twin sister|jel 100|dirty shirley|pink taco|runt 50|ss 100|pt 20"),
    "JCM": ("marshall", "jcm 800|jcm 900|jcm 2000"),
    "AC30": ("vox", "ac 30"),
    "FENDERTWIN": ("fender", "twin reverb"),
    "SOLDANO": ("soldano", "slo 100|slo 30"),
    "MESABOOGIEDUAL": ("mesa", "dual rectifier|dual recto"),
    "DIEZEL": ("diezel", "vh 4|herbert"),
}


def model_skin(title):
    words = " " + " ".join(re.findall("[a-z]+|[0-9]+", title.lower())) + " "
    if re.search(" (fractal|syn|synergy|m b) ", words):
        return None
    brands = [(skin, models) for skin, (brand, models) in MODELS.items()
              if f" {brand} " in words]
    if len(brands) == 1:
        skin, models = brands[0]
        if re.search(f" ({models}) ", words):
            return skin
    return None


def refine_models(catalog, records, choices):
    # Preserve same-family variants and titles shared by amps and pedals.
    kinds = defaultdict(set)
    for row in records:
        kinds[row[2]].add(row[5])
    for title, types in kinds.items():
        h = fnv(title.encode())
        if types != {"amp"} or h not in catalog:
            continue
        skin = model_skin(title)
        if skin:
            family = choices.index(skin) + 1
            if choices[catalog[h] - 1] not in FAMILIES[family - 1].split():
                catalog[h] = family


def generate():
    hashes, ids = (DATA / "amp_catalog.inc").read_text().split("title_ids")
    hashes = re.findall(r"0x[0-9a-f]+u", hashes)
    ids = list(map(int, re.findall(r"\d+", ids)))
    if len(hashes) != len(ids) or not hashes or hashes != sorted(set(hashes), key=lambda x: int(x[:-1], 16)):
        raise ValueError("Expected sorted unique hashes and an ID per hash")
    if max(ids) > len(FAMILIES):
        raise ValueError("Unknown family")
    # ID zero means an unsupported picture. Leave the existing matcher in charge.
    catalog = {int(h[:-1], 16): i for h, i in zip(hashes, ids) if i}
    choices = [family.split()[0] for family in FAMILIES]
    variants = {}
    for i, family in enumerate(FAMILIES, start=1):
        for variant in family.split()[1:]:
            choices.append(variant)
            variants[variant.lower()] = (i, len(choices))

    # The larger catalog only has family IDs. Refine those when the smaller
    # sample identifies a variant, without guessing from a truncated title.
    titles = defaultdict(set)
    for row in rows(SAMPLE):
        title = row[2].encode()
        if len(title) < 34:
            titles[fnv(title)].add((title, row[5], row[6]))
    count = 0
    for h, records in titles.items():
        if len(records) != 1:
            continue
        _, kind, image = next(iter(records))
        if kind == "amp" and image in variants:
            family, variant = variants[image]
            if h not in catalog or catalog[h] == family:
                catalog[h] = variant
                count += 1
    print(count, "variant titles")
    records = rows(FULL)
    refine_models(catalog, records, choices)
    rules = normalization_rules(records)
    normalized, exact = split_catalog(catalog, records, rules)
    print(len(catalog), "originals,", len(normalized), "normalized keys,", len(exact), "exact exceptions")
    text = "// Generated by source/skin_images/tonenet.py --generate. FNV-1a over UTF-8.\n"
    text += "static const struct { const char *from, *to; } ToneReplacements[] = {\n"
    for src, dst in sorted(rules.items()):
        text += f"    {{{json.dumps(src)}, {json.dumps(dst)}}},\n"
    text += "};\n"
    text += "static const uint8_t ToneFamilies[] = {\n    0,\n"
    for skin in choices:
        text += f"    AMP_SKIN_{skin},\n"
    text += "};\n"
    # Keep pedals, bass amps, specialty brands and the more specific variants.
    text += "static const uint8_t ToneCorrectable[SKIN_MAX] = {\n"
    for family in FAMILIES[:18] + ["TONEXAMPBLACK"]:
        if family.startswith("BA500"):
            continue
        text += f"    [AMP_SKIN_{family.split()[0]}] = 1,\n"
    text += "};\n"
    for prefix, table in (("Tone", normalized), ("ExactTone", exact)):
        pairs = sorted(table.items())
        for name, items, width in ((f"uint32_t {prefix}Hashes", [f"0x{h:08x}u" for h, _ in pairs], 8),
                                   (f"uint8_t {prefix}Ids", [str(i) for _, i in pairs], 24)):
            text += f"static const {name}[] = {{\n"
            for i in range(0, len(items), width):
                text += "    " + ", ".join(items[i:i + width]) + ",\n"
            text += "};\n"
    (MAIN / "skin_tonenet.inc").write_text(text)


def evaluate(lib, full=False):
    match = ctypes.CDLL(str(lib)).skin_match_name
    match.restype = ctypes.c_uint8
    match.argtypes = [ctypes.c_char_p]
    enum = (MAIN / "control.h").read_text().split("enum Skins")[1].split("SKIN_MAX")[0]
    skins = re.findall(r"^\s*((?:AMP|PEDAL)_SKIN_\w+),", enum, re.M)
    families = {image: row[0] for row in rows(DATA / "images.csv") for image in row[5].split()}
    aliases = {"ENGL": "engl650", "LONESTAR": "mesalonestar", "ACOUSTIC": "bassacoustic",
               "TRACE": "traceelliot"}
    def image_id(skin):
        name = skin.removeprefix("AMP_SKIN_")
        return aliases.get(name, name.lower())
    sample = rows(FULL if full else SAMPLE)
    results = [(row[5], row[6], skins[match(row[2].encode()[:33])]) for row in sample]
    if full:
        # Measure consistency with the title rules separately from the uploader's artwork.
        models = {family.split()[0]: family.split() for family in FAMILIES}
        pairs = [(model_skin(row[2]), skin.removeprefix("AMP_SKIN_"))
                 for row, (kind, _, skin) in zip(sample, results) if kind == "amp"]
        known = [(model, skin) for model, skin in pairs if model]
        print("brand/model agreement", sum(skin in models[model] for model, skin in known), "/", len(known))
    amps = [(image, skin) for kind, image, skin in results if kind == "amp"]
    mapped = [(image, skin) for image, skin in amps if image in families]
    print("amp", len(amps), "generic", sum(s == "AMP_SKIN_TONEXAMPBLACK" for _, s in amps),
          "classified as pedal", sum(s.startswith("PEDAL_") for _, s in amps))
    print("same image ID", sum(i == s.removeprefix("AMP_SKIN_").lower() for i, s in amps), "/", len(amps))
    print("family agreement", sum(families.get(image_id(s)) == families[i] for i, s in mapped), "/", len(mapped))
    pedals = [s for kind, _, s in results if kind == "stomp"]
    print("pedal detection", sum(s.startswith("PEDAL_") for s in pedals), "/", len(pedals))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--generate", action="store_true")
    parser.add_argument("--library", type=Path, help="score an existing matcher shared library")
    parser.add_argument("--full", action="store_true", help="score the full ToneNET catalog")
    args = parser.parse_args()
    if args.generate:
        generate()
    elif args.library:
        evaluate(args.library.resolve(), args.full)
    else:
        with tempfile.TemporaryDirectory() as tmp:
            lib = Path(tmp) / "matcher.so"
            subprocess.run(["cc", "-shared", "-fPIC", "-O2", "-I", ROOT / "simulator/stubs",
                            MAIN / "skin_match.c", MAIN / "skin_merge.c", MAIN / "skin_names.c", MAIN / "skin_words.c",
                            "-o", lib], check=True)
            evaluate(lib, args.full)
