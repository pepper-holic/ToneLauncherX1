Modified in 2026 for an unofficial version, see NOTICE
Bin files made by ../generator/generate.py (python generate.py), in the format of https://lvgl.io/tools/imageconverter

Settings:
LVGL v8
CF_TRUE_COLOR_ALPHA
Binary RGB565
Dither not checked
Big endian not checked
The individual .bin files are raw LVGL images. Run python build_skins.py
to create skins.bin with independent LZ4 blocks and CRC32 checksums.
Repacking needs system liblz4 or the Python lz4 package. Firmware builds
use the prebuilt skins.bin. Flash both the app and skins for this format.
Older firmware needs the matching uncompressed skins.bin when downgrading.
