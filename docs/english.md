# 3DS Simplified Chinese font cache

Use the console's own Simplified Chinese font without replacing the global shared font. No fonts or game files are included. MIT applies to this project's code only.

Add `source/` and `include/` to a devkitPro project. Initialize FS and graphics first and load once on the main thread. Use **one** of these paths:

- **Citro2D**: `CnFont raw = cnfont_read_raw();` Pass non-null `raw.data` and `raw.size` to `C2D_FontLoadFromMem`, then `free(raw.data)`. Use `C2D_TextFontParse` or fall back to the default text API. [Complete example](../examples/main.c): `make example` with `3ds-dev` installed. This path briefly holds two copies.
- **libctru**: `CnFont3DS cn = cnfont_open();` Use `cn.font` with libctru glyph APIs after a null check. This is already relocated. Call `cnfont_close(&cn)` after the last use. `CNFONT_SYSTEM` indicates a borrowed fallback that may lack Chinese glyphs.
- **Portable C99**: `cnfont_load` takes an allocator pair and a lazy FILE opener. See [tests](../tests/test.c); run `make test` on a host. No system font required for tests.

The library reads `sdmc:/nsui-vc-zh-Hans-v1.bin` first. On a miss, it needs read access to NAND title `0004009B00014102` and `cbf_zh-Hans-CN.bcfnt.lz`. A failed cache write still allows in-memory use. Calls must be serialized. Remove the cache to refresh it after changing the installed font. Do not redistribute it.

**NSC1 v1**: ASCII `NSC1`, little-endian uint32 payload length, little-endian uint32 FNV-1a of the payload, then unrelocated CFNT v3 bytes. This is compatible with NSUI-Exp-cn's shared cache. Never store process pointers or custom fonts here. The checksum detects accidental corruption, not tampering.
