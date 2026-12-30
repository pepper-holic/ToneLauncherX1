# Matching and packing amp and pedal pictures

[한국어](ToneNET.md) · [Gallery](../../docs/skins.md) · [Historical measurements in Korean](ToneNET-history.md)

All three boards use the same catalog and artwork. Sizes below come from `16bit/skins.bin` at upstream `1b98fb1`. Normal builds use the checked-in files offline without the original CSVs.

## From a preset name to a picture

1. `skin_choice.c` looks for a manual choice under the **exact preset name**. The `scenes` partition keeps the last 40 choices. “By name” removes that entry.
2. `skin_match.c` splits letters and digits into words and checks the known TONEX names in `skin_names.c`. A hit ends the search.
3. The first matching rule in `skin_words.c` wins. On a miss, try similar brands and another word split at capital letters. Otherwise use the generic pedal or amp as a candidate.
4. Only a `ToneCorrectable` candidate or a match on the bare `808` rule permits catalog lookup. Explicit `TS808` and `OD808` keep their own rules. For names up to 33 UTF-8 bytes, try exact exceptions first, then the normalized key. A miss leaves the candidate unchanged.
5. `Merged` in `skin_merge.c` resolves shared IDs to visible pictures. `Older` supplies substitutes for some IDs missing from earlier packs.

## Catalog generation and runtime

`model_skin` and `refine_models` in `tonenet.py` run on the PC when generating the table. For an existing amp-only title, one listed brand plus its specific model can correct the family. Preserve same-family variants, titles containing multiple listed brands and exclusions such as `Fractal`, `SYN`, `Synergy` and `M/B`.

| Preset | Skin |
|---|---|
| Friedman® BE-100 Deluxe HBE | `FRIEDMANN` |
| Plattinos MASA 2C+ 808 | `MESAMARKWOOD` |
| TS808 | `IBANEZGREEN` |
| UR Vintage creamy VOX AC 30 | `AC30` |

Normalization folds ASCII case and removes ASCII punctuation, whitespace and selected symbols including ® and ™. Digits and Korean letters remain. The 4,694 originals become 4,614 normalized keys and 45 exact exceptions. Ambiguous titles such as `Krank Rev 1` and `KRANK REV1` require exact matching. Both tables use binary search over sorted 32-bit FNV-1a hashes. An unseen name can still collide.

## Flash and PSRAM

| Item | Size |
|---|---:|
| Selectable pictures / internal IDs | 85 / 102 |
| Distinct raw images → LZ4 blocks | 12,064,105 → 2,998,009 B (−75.15%) |
| TLZ4 + index and padding, before ROW1 entries | 3,000,444 B |
| ROW1 · 23 × (776 × 84 × 2 + 8) | 2,998,648 B |
| `skins.bin` | 5,999,092 B |
| Free in partition | 2,192,908 / 8,192,000 B |
| PSRAM · 8 × 776 × 84 × 2 | 1,042,944 B |

The 75.15% saving compares image blocks alone. The complete pack also contains previews. ID 255 marks automatic selection and empty cells. `TLZ4` v1 reserves the first 800 bytes for compatibility. Each ID has four little-endian 32-bit fields for offset, compressed length, original length and CRC32. Images decode losslessly one at a time. Aliases share a block.

`ROW1` contains four-column RGB565 previews. Each of five sections starts a new row. `display_skin_list.c` prioritizes visible rows and prefetches neighbors. The eight-row cache is only part of total heap use. Allocation failure, an ordering mismatch or failed row validation falls back to scaling individual pictures. App-only OTA keeps the previous pack. Install matching app and artwork together for new pictures and cached rows.

## Add a picture and verify it

1. Append to `enum Skins` in `source/main/control.h` and mirror the order in `files` in `16bit/build_skins.py`. Preserve existing IDs. Check `MERGED` against `skin_merge.c`.
2. Register the design in `generator/`. `generate.py` needs NumPy, Pillow and the fonts listed in `parts.py`. Pass only the edited names and inspect the diff. No arguments redraws every picture.
3. Set the display position in `skin_order.c`. Put specific rules before generic ones in `skin_words.c`. Add positive and negative cases to `simulator/skin_tests.c` and update the gallery.
4. Install system liblz4 or Python lz4. Run from the repository root after [configuring the simulator](../../simulator/README.en.md).

```bash
python3 source/skin_images/16bit/build_skins.py
cmake --build simulator/build --parallel 8
ctest --test-dir simulator/build -R '^(module_tests|ui|ui_compact)$' --output-on-failure
```

## Optional catalog regeneration

Run only with Python 3.9+ and the following local inputs, which are outside the repository. `--generate` overwrites `source/main/skin_tonenet.inc`. The tests above work without these files.

- `FYI/ESP32_ToneNET/amp_catalog.inc`
- `FYI/ESP32_ToneNET/images.csv`
- `FYI/03_most_liked_10000.csv`
- `FYI/ToneNET_20261230/03_most_liked_1024.csv`

```bash
python3 source/skin_images/tonenet.py --generate
python3 source/skin_images/tonenet.py
python3 source/skin_images/tonenet.py --full
```

Default evaluation uses 1,024 entries and `--full` uses 10,000. Of the 296 amp rows recognized by the brand/model rules, 294 agreed with the target family. The same catalog built the table, so this does not estimate accuracy on unseen titles. Agreement with uploader artwork is a separate metric.
