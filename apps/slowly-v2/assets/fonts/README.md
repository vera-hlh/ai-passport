<p align="right">
  <a href="README.zh_CN.md">简体中文</a> · <strong>English</strong>
</p>

# Generated CJK fonts

`pq_font_16.c` and `pq_font_20.c` are LVGL 9 bitmap fonts generated from a licensed
Simplified Chinese typeface. They are build inputs: never edit them by hand, and never
commit the source font itself.

| Item | Value |
| --- | --- |
| Family | Noto Sans CJK SC Regular (Source Han Sans lineage) |
| Source file | `NotoSansCJKsc-Regular.otf`, 16 437 364 bytes |
| SHA-256 | `2c76254f6fc379fddfce0a7e84fb5385bb135d3e399294f6eeb6680d0365b74b` |
| Download | <https://raw.githubusercontent.com/notofonts/noto-cjk/main/Sans/OTF/SimplifiedChinese/NotoSansCJKsc-Regular.otf> |
| License | SIL Open Font License 1.1 — redistribution of the generated bitmaps is allowed; the OTF itself is not committed |
| Sizes | 14 px, 16 px and 20 px, 4 bpp, PLAIN (uncompressed) |
| Coverage | 1051 unique code points generated from a 984-character set (`tools/font_charset.txt`) plus printable ASCII |
| Flash cost | about 96.0 KB + 124.2 KB + 190.6 KB of glyph bitmaps, plus descriptors |

## Why not `lv_font_conv`

Version 1.5.3 produces corrupted bitmaps under current Node, which shows up on the
device as garbled text across the whole screen. The details and the reasoning are in
[LVGL 9 CJK bitmap font subsets](../../docs/reference/shinku-chen/lvgl-cjk-font-subsets.md).
`tools/gen_font.py` rasterises with Pillow and writes the LVGL format directly, then
parses its own output back and compares every glyph pixel by pixel.

## Regenerating

```bash
python tools/gen_font.py \
    --font /path/to/NotoSansCJKsc-Regular.otf --size 14 \
    --charset tools/font_charset.txt \
    --output assets/fonts/pq_font_14.c --name pq_font_14
python tools/gen_font.py \
    --font /path/to/NotoSansCJKsc-Regular.otf --size 16 \
    --charset tools/font_charset.txt \
    --output assets/fonts/pq_font_16.c --name pq_font_16
python tools/gen_font.py \
    --font /path/to/NotoSansCJKsc-Regular.otf --size 20 \
    --charset tools/font_charset.txt \
    --output assets/fonts/pq_font_20.c --name pq_font_20
```

## Adding characters

1. Add the new UI strings to `tools/font_charset.txt` (or fix the string).
2. `python tools/gen_font.py --check --charset tools/font_charset.txt main` — it fails
   with the missing code points; the repository gate runs the same command.
3. Regenerate both sizes; the line height follows the font metrics (24 px and 30 px), so
   check layout if you switch typefaces.

## Latin and IPA fonts

`pq_font_word_32.c` (headword), `pq_font_ipa_20.c` (IPA), and `pq_font_latin_16.c`
(English example) come from a Noto Sans Regular subset. The CJK font has no IPA
glyphs, so it cannot render `/.../`.

| Item | Value |
| --- | --- |
| Family | Noto Sans Regular (SIL Open Font License 1.1) |
| Source | Google Fonts CSS subset: `family=Noto+Sans&text=<printable ASCII + IPA>` |
| Subset TTF | 17,696 bytes, SHA-256 `FD4AC3FF772B29079E242E323A5341D9DCDE3C0D4885F7800844D3E88BE6E835` |
| Coverage | printable ASCII plus `æ ɑ ɒ ɔ ə ɜ ɡ ɪ ʃ ʊ ʌ ʒ ˈ ː θ ð ŋ` (θ comes from the Greek glyph; the plain Latin subset lacks it) |
| Sizes | 32 px / 20 px / 16 px, 4 bpp, PLAIN |
| Line heights | 45 px / 28 px / 23 px |

Regenerate after fetching the subset TTF with the CSS method above (keep it outside
the repository):

```bash
python tools/gen_font.py --font /path/to/NotoSansSubset.ttf --size 32 \
    --charset tools/font_charsets/ascii.txt \
    --output assets/fonts/pq_font_word_32.c --name pq_font_word_32
python tools/gen_font.py --font /path/to/NotoSansSubset.ttf --size 20 \
    --charset tools/font_charsets/ipa.txt \
    --output assets/fonts/pq_font_ipa_20.c --name pq_font_ipa_20
python tools/gen_font.py --font /path/to/NotoSansSubset.ttf --size 16 \
    --charset tools/font_charsets/ascii.txt \
    --output assets/fonts/pq_font_latin_16.c --name pq_font_latin_16
```

`tools/font_charsets/ipa.txt` lists the IPA characters; `ascii.txt` only contains a
space because `gen_font.py` always includes printable ASCII. Device rendering of
`/.../` and the IPA line still needs an on-device check.










