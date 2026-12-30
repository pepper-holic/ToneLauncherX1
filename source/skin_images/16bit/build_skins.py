import ctypes
import ctypes.util
from pathlib import Path
import zlib
import struct
import argparse
import re

# List of input binary files
# Must match indexes/order with controller code!    
files = [
        "jcm.bin",          # AMP_SKIN_JCM,
        "slvrface.bin",     # AMP_SKIN_SILVERFACE,
        "tnxablk.bin",      # AMP_SKIN_TONEXAMPBLACK,
        "5150.bin",         # AMP_SKIN_5150,
        "ampgchrm.bin",     # AMP_SKIN_AMPEGCHROME,
        "fndrtwdg.bin",     # AMP_SKIN_FENDERTWEEDBIG,
        "fndrhtrd.bin",     # AMP_SKIN_FENDERHOTROD,
        "msbogdul.bin",     # AMP_SKIN_MESABOOGIEDUAL,
        "elgntblu.bin",     # AMP_SKIN_ELEGANTBLUE,
        "mdnwhplx.bin",     # AMP_SKIN_MODERNWHITEPLEXI,
        "roljazz.bin",      # AMP_SKIN_ROLANDJAZZ,
        "orngr120.bin",     # AMP_SKIN_ORANGEOR120,
        "mdnbkplx.bin",     # AMP_SKIN_MODERNBLACKPLEXI,
        "fndrtwin.bin",     # AMP_SKIN_FENDERTWIN,
        "ba500.bin",        # AMP_SKIN_BA500,
        "msamkwd.bin",      # AMP_SKIN_MESAMARKWOOD,
        "mesamkv.bin",      # AMP_SKIN_MESAMARKV,
        "jtm.bin",          # AMP_SKIN_JTM,
        "jbdumble.bin",     # AMP_SKIN_JBDUMBLE1,
        "jetcity.bin",      # AMP_SKIN_JETCITY,
        "ac30.bin",         # AMP_SKIN_AC30,
        "evh.bin",          # AMP_SKIN_EVH,
        "tnxared.bin",      # AMP_SKIN_TONEXAMPRED,
        "friedman.bin",     # AMP_SKIN_FRIEDMANN,
        "supro.bin",        # AMP_SKIN_SUPRO,
        "diezel.bin",       # AMP_SKIN_DIEZEL,
        "whtmdrn.bin",      # AMP_SKIN_WHITEMODERN,
        "woodamp.bin",      # AMP_SKIN_WOODAMP,
        "bigmuff.bin",      # PEDAL_SKIN_BIGMUFF,
        "bossblk.bin",      # PEDAL_SKIN_BOSSBLACK,
        "bossslvr.bin",     # PEDAL_SKIN_BOSSSILVER,
        "bossyel.bin",      # PEDAL_SKIN_BOSSYELLOW,
        "fuzzred.bin",      # PEDAL_SKIN_FUZZRED,
        "fuzzslvr.bin",     # PEDAL_SKIN_FUZZSILVER,
        "ibnzblue.bin",     # PEDAL_SKIN_IBANEZBLUE,
        "ibnzdblu.bin",     # PEDAL_SKIN_IBANEZDARKBLUE,
        "ibnzgrn.bin",      # PEDAL_SKIN_IBANEZGREEN,
        "ibnzred.bin",      # PEDAL_SKIN_IBANEZRED,
        "klongld.bin",      # PEDAL_SKIN_KLONGOLD,
        "lifepdl.bin",      # PEDAL_SKIN_LIFEPEDAL,
        "mngglry.bin",      # PEDAL_SKIN_MORNINGGLORY,
        "mxrdbbl.bin",      # PEDAL_SKIN_MXRDOUBLEBLACK,
        "mxrdblrd.bin",     # PEDAL_SKIN_MXRDOUBLERED,
        "mxrsngbk.bin",     # PEDAL_SKIN_MXRSINGLEBLACK,
        "mxrsnggd.bin",     # PEDAL_SKIN_MXRSINGLEGOLD,
        "mxrsnggn.bin",     # PEDAL_SKIN_MXRSINGLEGREEN,
        "mxrsgorg.bin",     # PEDAL_SKIN_MXRSINGLEORANGE,
        "mxrsngwh.bin",     # PEDAL_SKIN_MXRSINGLEWHITE,
        "mxrsngyl.bin",     # PEDAL_SKIN_MXRSINGLEYELLOW,
        "ratyell.bin",      # PEDAL_SKIN_RATYELLOW,
        "bogner.bin",       # AMP_SKIN_BOGNER,
        "victory.bin",      # AMP_SKIN_VICTORY,
        "engl.bin",         # AMP_SKIN_ENGL,
        "hiwatt.bin",       # AMP_SKIN_HIWATT,
        "laney.bin",        # AMP_SKIN_LANEY,
        "randall.bin",      # AMP_SKIN_RANDALL,
        "revv.bin",         # AMP_SKIN_REVV,
        "prs.bin",          # AMP_SKIN_PRS,
        "lonestar.bin",     # AMP_SKIN_LONESTAR,
        "hughes.bin",       # AMP_SKIN_HUGHES,
        "soldano.bin",      # AMP_SKIN_SOLDANO,
        "blkstar.bin",      # AMP_SKIN_BLACKSTAR,
        "matchlss.bin",     # AMP_SKIN_MATCHLESS,
        "tworock.bin",      # AMP_SKIN_TWOROCK,
        "rack.bin",         # AMP_SKIN_RACK,
        "darkglas.bin",     # AMP_SKIN_DARKGLASS,
        "aguilar.bin",      # AMP_SKIN_AGUILAR,
        "gallien.bin",      # AMP_SKIN_GALLIEN,
        "tnxpedal.bin",     # PEDAL_SKIN_TONEXPEDAL,
        "milkman.bin",     # AMP_SKIN_MILKMAN,
        "acoustic.bin",    # AMP_SKIN_ACOUSTIC,
        "trace.bin",       # AMP_SKIN_TRACE,
        "jubilee.bin",      # AMP_SKIN_SILVERJUBILEE,
        "dumble.bin",       # AMP_SKIN_DUMBLE,
        "mezza.bin",        # AMP_SKIN_MEZZABARBA,
        "marsred.bin",      # AMP_SKIN_MARSHALLRED,
        "bass53.bin",       # AMP_SKIN_BASSMAN53,
        "powerbal.bin",     # AMP_SKIN_ENGLPOWERBALL,
        "tweedsm.bin",      # AMP_SKIN_FENDERTWEEDSMALL,
        "jbdmb2.bin",       # AMP_SKIN_JBDUMBLE2,
        "jbdmb3.bin",       # AMP_SKIN_JBDUMBLE3,
        "jbtwin.bin",       # AMP_SKIN_JBFENDERTWIN,
        "ac30cu.bin",       # AMP_SKIN_AC30COPPER,
        "jbmk4.bin",        # AMP_SKIN_JBMARSHALLMK4,
        "mxrred.bin",       # PEDAL_SKIN_MXRSINGLERED,
        "klonslv.bin",      # PEDAL_SKIN_KLONSILVER,
        "bassmuf.bin",      # PEDAL_SKIN_BIGMUFFBASS,
        "ampgb15.bin",      # AMP_SKIN_AMPEGB15,
        "orngbass.bin",     # AMP_SKIN_ORANGEBASS,
        "markbass.bin",     # AMP_SKIN_MARKBASS,
        "fndrbass.bin",     # AMP_SKIN_FENDERBASS,
        "hartke.bin",       # AMP_SKIN_HARTKE,
        "swr.bin",          # AMP_SKIN_SWR,
        "ashdown.bin",      # AMP_SKIN_ASHDOWN,
        "msasubwy.bin",     # AMP_SKIN_MESASUBWAY,
        "sunn.bin",         # AMP_SKIN_SUNN,
        "ampgvr.bin",       # AMP_SKIN_AMPEGVR,
        "ampgcl.bin",       # AMP_SKIN_AMPEGCL,
        "ampgpro.bin",      # AMP_SKIN_AMPEGPRO,
        "redseven.bin",     # AMP_SKIN_REDSEVEN,
        "drz.bin",          # AMP_SKIN_DRZ,
        "egnater.bin",      # AMP_SKIN_EGNATER,
    ]

# Pictures that were too similar. They keep their number, because it can be saved in a controller,
# and use the picture of another one. The same as Merged[] in skin_merge.c
MERGED = {
    "tnxared.bin": "tnxablk.bin",
    "bossblk.bin": "bossyel.bin",
    "bossslvr.bin": "bossyel.bin",
    "fuzzslvr.bin": "fuzzred.bin",
    "lifepdl.bin": "tnxpedal.bin",
    "ibnzblue.bin": "ibnzgrn.bin",
    "ibnzred.bin": "ibnzgrn.bin",
    "mxrdblrd.bin": "mxrsgorg.bin",
    "mxrsngbk.bin": "mxrsgorg.bin",
    "mxrsnggn.bin": "mxrsgorg.bin",
    "mxrsngwh.bin": "mxrsgorg.bin",
    "mxrsngyl.bin": "mxrsgorg.bin",
    "mdnwhplx.bin": "mdnbkplx.bin",
    "ac30cu.bin": "ac30.bin",
    "jbdmb2.bin": "jbdumble.bin",
    "jbdmb3.bin": "jbdumble.bin",
    "jbmk4.bin": "jcm.bin",
}
output_bin = "skins.bin"

# Keep the 100 legacy length fields zero so old firmware skips compressed data.
LEGACY_SIZE = 100 * 8
MAX_FILES = 255  # 0xff is automatic
PARTITION_SIZE = 0x7D0000
ENTRY = struct.Struct("<IIII")


def compressor():
    try:
        import lz4.block
        return lambda data: lz4.block.compress(data, store_size=False)
    except ImportError:
        library = ctypes.util.find_library("lz4")
        if not library:
            raise SystemExit("Install the Python lz4 package or system liblz4")
        lib = ctypes.CDLL(library)
        lib.LZ4_compressBound.argtypes = [ctypes.c_int]
        lib.LZ4_compress_default.argtypes = [ctypes.c_char_p, ctypes.c_void_p, ctypes.c_int, ctypes.c_int]

        def compress(data):
            buf = ctypes.create_string_buffer(lib.LZ4_compressBound(len(data)))
            size = lib.LZ4_compress_default(data, buf, len(data), len(buf))
            if not size:
                raise ValueError("LZ4 compression failed")
            return buf.raw[:size]

        return compress


# Opaque, ready-to-blit WS43B list rows. Keep the source image blocks
# independent of the list layout so older TLZ4 readers can still use them.
COLUMNS, CELL_WIDTH, HEIGHT = 4, 194, 84
WIDTH = COLUMNS * CELL_WIDTH
PANEL = 0x2104  # COLOR_PANEL in RGB565
BACKGROUND = 0x1082


def mix(a, b, alpha):
    color = 0
    for shift, mask in ((11, 31), (5, 63), (0, 31)):
        x, y = (a >> shift) & mask, (b >> shift) & mask
        color |= ((x * alpha + y * (255 - alpha) + 128) // 255) << shift
    return color


def paint_cell(row, column, raw):
    # Same four samples and alpha as display_skin_list.c's legacy shrink().
    source = memoryview(raw)[4:]
    width = (len(source) // 3) // 133
    w, h = width * 176 // 397, 133 * 176 // 397
    origin = column * CELL_WIDTH
    for y in range(3, HEIGHT - 3):
        inset = 4 if y in (3, HEIGHT - 4) else 3
        start = (y * WIDTH + origin + inset) * 2
        length = CELL_WIDTH - inset * 2
        row[start:start + length * 2] = struct.pack("<H", PANEL) * length
    for y in range(h):
        line = (y * 132 // h) * width * 3
        dest = ((y + (HEIGHT - h) // 2) * WIDTH + origin + (CELL_WIDTH - w) // 2) * 2
        for x in range(w):
            left = line + (x * (width - 1) // w) * 3
            a, b = struct.unpack_from("<HxH", source, left)
            c, d = struct.unpack_from("<HxH", source, left + width * 3)
            color = mix(mix(a, b, 127), mix(c, d, 127), 127)
            struct.pack_into("<H", row, dest + x * 2, mix(color, PANEL, source[left + 2]))


def append_rows(result, folder):
    main = Path(__file__).resolve().parents[2] / "main"
    enum = (main / "control.h").read_text(encoding="utf-8").split("enum Skins")[1].split("SKIN_MAX")[0]
    names = re.findall(r"^\s*((?:AMP|PEDAL)_SKIN_\w+),", enum, re.M)
    order = (main / "skin_order.c").read_text(encoding="utf-8").split("SkinOrder[]")[1].split("};")[0]
    ids = [names.index(name) for name in re.findall(r"(?:AMP|PEDAL)_SKIN_\w+", order)]
    if len(names) != len(files) or sorted(ids) != [i for i, f in enumerate(files) if f not in MERGED]:
        raise ValueError("SkinOrder, enum and file list disagree")
    source = (main / "skin_order.c").read_text(encoding="utf-8")
    firsts = source.split("SkinSectionFirst[")[1].split("{")[1].split("}")[0]
    starts = [ids.index(names.index(name)) for name in re.findall(r"\w+_SKIN_\w+", firsts)] + [len(ids)]
    if starts[0] != 0 or starts != sorted(set(starts)):
        raise ValueError("The sections are not in the order of SkinOrder")
    # each section starts in a row of its own
    groups = [ids[i:min(i + COLUMNS, end)] for start, end in zip(starts, starts[1:]) for i in range(start, end, COLUMNS)]
    count = len(groups)
    result.extend(bytes(-len(result) % 4))
    # Reuse only the offset words in the legacy area, never the lengths.
    struct.pack_into("<4s4xI4xI4x", result, 32, b"ROW1", len(result), count)
    index = len(result)
    result.extend(bytes(count * 8))
    for i, group in enumerate(groups):
        row = bytearray(struct.pack("<H", BACKGROUND) * (WIDTH * HEIGHT))
        for column, skin in enumerate(group):
            paint_cell(row, column, (folder / files[skin]).read_bytes())
        struct.pack_into("<4sI", result, index + i * 8, bytes(group).ljust(4, b"\xff"), zlib.crc32(row))
        result.extend(row)


def build(folder):
    if not 0 < len(files) <= MAX_FILES:
        raise ValueError("Too many skin IDs")
    compress = compressor()
    result = bytearray(LEGACY_SIZE + len(files) * ENTRY.size)
    places = {}
    for i, filename in enumerate(files):
        name = MERGED.get(filename, filename)
        if name not in places:
            raw = (folder / name).read_bytes()
            header, = struct.unpack_from("<I", raw)
            width = (header >> 10) & 2047
            if (width not in (163, 397) or header != (5 | width << 10 | 133 << 21)
                    or len(raw) != 4 + width * 133 * 3):
                raise ValueError(f"Unexpected LVGL image: {name}")
            block = compress(raw)
            places[name] = (len(result), len(block), len(raw), zlib.crc32(raw))
            result.extend(block)
        ENTRY.pack_into(result, LEGACY_SIZE + i * ENTRY.size, *places[name])
    append_rows(result, folder)
    if len(result) > PARTITION_SIZE:
        raise ValueError(f"Skins exceed partition by {len(result) - PARTITION_SIZE} bytes")
    struct.pack_into("<4s4xI4xI4xI4x", result, 0, b"TLZ4", 1, len(files), len(result))
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Pack independent LZ4 blocks for WS43B")
    parser.add_argument("--max-files", type=int, default=MAX_FILES)
    args = parser.parse_args()
    if len(files) > args.max_files:
        parser.error(f"{len(files)} skins exceed requested limit {args.max_files}")
    folder = Path(__file__).resolve().parent
    data = build(folder)
    (folder / output_bin).write_bytes(data)
    print(f"{len(files)} IDs, {len(data)} bytes, {PARTITION_SIZE - len(data)} bytes free")
