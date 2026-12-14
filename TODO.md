# TODO

Caller guidance for keeping AA draw on the fast path:
[`Docs/PERFORMANCE.md`](Docs/PERFORMANCE.md).

## FreeType upgrade

- [ ] Vendor FreeType **2.10.4** (C89-compatible ceiling; enables `FT_LOAD_COLOR`, CBDT/CBLC, COLR/CPAL v0).
- [ ] Re-port Amiga `ftsystem.c` (DOS I/O + memory pools) against the new tree.
- [ ] Update makefiles / object lists for the new FreeType source layout (keep TT + sfnt + smooth + raster; enable color bitmap support as needed).
- [ ] Confirm existing mono/gray rendering still works unchanged before adding color paths.

## Emoji / color glyph support

- [ ] Load color glyphs with `FT_LOAD_COLOR` when the face has color (`FT_HAS_COLOR`).
- [ ] Add BGRA (`FT_PIXEL_MODE_BGRA`) blit path for RGB RastPorts (OS4 / MorphOS first; planar 8-bit out of scope).
- [ ] Extend glyph cache to store and look up color (BGRA) bitmaps.
- [ ] Optional: COLR/CPAL v0 via FreeType’s composed color render (or layer API).
- [ ] Document supported emoji formats (CBDT vs COLR v0) and memory/cache implications.

## Faster / optimised rendering

- [x] Stop always using `FT_LOAD_TARGET_MONO` on the antialiased path; use an appropriate load target for AA.
- [x] Tighten / review bitmap cache behaviour around `CACHELIMIT` (evict until under limit).
- [x] Finish inverse-gamma path: fill `re_AntiGamma` and use decode→lerp→encode in `blend()`.
- [x] 32-level blend LUT (gamma baked at build; soft pixels are table lookups).
- [x] Shared ARGB render-buffer pool (4 slots) for blend calls.
- [x] Inline MinList LRU splice in `cache_find_bitmap`.
- [x] Composited soft-style bold (`TT_SoftStyle_Bolded`) cached as one smear glyph.
- [x] Direct 32-bit framebuffer blit for BGRA32 / ARGB32 / RGBA32 with blend LUT (no Read/WritePixelArray on that path).
- [x] Opaque soft-pixel short-circuit already skips blend; prefer JAM2 when the fill is known.

## Suggested order

1. Bump FreeType to 2.10.4 and keep mono + gray working.
2. Add BGRA emoji blit for RGB RastPorts + cache support.
3. ~~Optimise the existing gray alphablend path.~~ (LUT + pool landed in 7.4)

## fountain.library support APIs (any TTEngine caller)

Needed so `fountain.library` (diskfont bullet shim) and layout apps do not invent
raster/metrics policy outside TTEngine. Prefer these over shim-side FreeType.

- [x] `TT_GetGlyphMapA` / `TT_FreeGlyphMap` — mono (1-bit) single-glyph bitmap + bearings + advance
- [x] `TT_GetGlyphMetricsA` — bearings/advance/bbox without allocating a bitmap
- [x] `TT_GetKerning` — pair adjustment at current size (pixels)
- [x] `TT_FontMemory` / `TT_FontMemorySize` / `TT_FaceIndex` — open SFNT from RAM (V7.4)
- [x] `TT_Matrix` (2×2 16.16) — overrides ScaleX/Y + ShearSin/Cos when set
- [x] `TT_EmboldenX` / `TT_EmboldenY` — 16.16 em fraction (gray smear / mono Embolden)
- [x] `TT_ScaleY` — pair with existing `TT_ScaleX`
- [x] `TT_ShearSin` / `TT_ShearCos` — diskfont OT_Shear* encoding
- [ ] `TT_Rotate` convenience attr (degrees → matrix) if callers need it
