import ctypes
import ctypes.util
from pathlib import Path
import zlib
import struct
import argparse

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
    ]

# Pictures that were too similar. They keep their number, because it can be saved in a controller,
# and use the picture of another one. The same as Merged[] in skin_merge.c
MERGED = {
    "slvrface.bin": "fndrtwin.bin",
    "fndrhtrd.bin": "fndrtwin.bin",
    "mdnwhplx.bin": "jcm.bin",
    "mdnbkplx.bin": "jcm.bin",
    "jtm.bin": "jcm.bin",
    "msamkwd.bin": "mesamkv.bin",
    "lonestar.bin": "mesamkv.bin",
    "jetcity.bin": "soldano.bin",
    "tnxared.bin": "tnxablk.bin",
    "revv.bin": "tnxablk.bin",
    "hughes.bin": "tnxablk.bin",
    "bossblk.bin": "bossyel.bin",
    "bossslvr.bin": "bossyel.bin",
    "fuzzslvr.bin": "fuzzred.bin",
    "lifepdl.bin": "tnxpedal.bin",
    "ibnzblue.bin": "ibnzgrn.bin",
    "ibnzdblu.bin": "ibnzgrn.bin",
    "ibnzred.bin": "ibnzgrn.bin",
    "mxrdbbl.bin": "mxrsgorg.bin",
    "mxrdblrd.bin": "mxrsgorg.bin",
    "mxrsngbk.bin": "mxrsgorg.bin",
    "mxrsnggd.bin": "mxrsgorg.bin",
    "mxrsnggn.bin": "mxrsgorg.bin",
    "mxrsngwh.bin": "mxrsgorg.bin",
    "mxrsngyl.bin": "mxrsgorg.bin",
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
