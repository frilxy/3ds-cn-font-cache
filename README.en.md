# 3DS Font Cache (3DFC)

A C99 loader for Nintendo 3DS system fonts, with libctru and Citro2D examples. **Only Simplified Chinese (`zh-Hans`) is enabled.** The other language IDs are reserved and return `FONTCACHE_UNSUPPORTED`. No bundled fonts, global font replacement or plugin required. [中文](README.md) · [API](docs/API.md) · [Format](docs/format.md) · [MIT](LICENSE)

Add `source/` and `include/` to a devkitPro 3DS project. Compile `.c` files as C even in a C++ project. Call once on the main thread after FS, APT and graphics initialization. Serialize calls and reuse the result until shutdown.

- [Citro2D](examples/citro2d/main.c): use `fontcache_read_raw()` or `fontcache_read_raw_ex`. Import non-null data with `C2D_FontLoadFromMem(raw.data, raw.size)` and `free(raw.data)` afterwards. Use `C2D_TextFontParse` and eventually `C2D_FontFree`. Fall back to default text explicitly if import fails. Both heaps briefly hold a copy.
- [libctru](examples/libctru/main.c): `FontCache3DS cn = fontcache_open();` Check `cn.font` before use. Already relocated. `FONTCACHE_SYSTEM` is a borrowed fallback; always release via `fontcache_close(&cn)`.
- Portable core: compile `source/fontcache.c` and `source/fontcache_cache.c` with `source/internal.h`, `source/crc32_table.inc` and `include/fontcache.h`. `fontcache_load` accepts an allocator pair and lazy source opener. Supply an existing cache directory or `NULL` for no cache. Release returned data with the same allocator. The core returns diagnostics but does not write logs.

### Optional single-buffer adapter (1.1.0)

`make example-single` checks the installed Citro2D package and builds `build/citro2d-single.3dsx`. **Private ABI dependency**: compile `adapters/citro2d/fontcache_c2d.c` only for verified Citro2D 1.6.0 (`-DFONTCACHE_C2D_ABI=10600`) or 1.7.0 (`10700`). Retain [its license](adapters/citro2d/LICENSE.citro2d). Include `fontcache_c2d.h`, use `fontcache_c2d_load(&opts, &report)` and release only with `fontcache_c2d_free(font)` after GPU use, **never `C2D_FontFree`**. NULL indicates failure; use the default text API if appropriate. Other versions should use the original public API. Both modes retain the v1 file format and benefit from buffered I/O and byte-table CRC32. `FONTCACHE_IO_SIZE=0` uses a 512-byte stack buffer; define `FONTCACHE_SMALL_CRC` to use the small CRC table.

```c
FontCacheOptions opts = {"myapp", 0, FONTCACHE_ZH_HANS};
FontCacheReport report;
FontCacheData raw = fontcache_read_raw_ex(&opts, &report);
```

3DS defaults: `sdmc:/3ds/3dfc/cache/zh-Hans.3dfc` shared across apps and `sdmc:/3ds/3dfc/logs/myapp.log` overwritten on each load. Use a stable ASCII app ID (letters, digits, `_`, `-`, 1–32 characters); otherwise CIA builds try the program ID and 3DSX builds use `default`. `FONTCACHE_NO_LOG` disables log writes. Choose at most one cache mode: `FONTCACHE_CACHE_ONLY` (strict, no system fallback), `FONTCACHE_FORCE_REFRESH`, or `FONTCACHE_NO_CACHE`. The last two require title access. A failed cache write never discards a usable font.

On a miss the library reads `cbf_zh-Hans-CN.bcfnt.lz` from NAND title `0004009B00014102`. Permissions depend on the runtime. Files are original CFNT bytes prefixed by a 32-byte little-endian header: `3DFC`, u16 version 1, u16 header size 32, u64 title ID, u32 payload size, u32 ZIP CRC32 over payload, u32 zero flags, u32 zero reserved. Do not redistribute caches. The experimental NSC1 files and `cnfont_*` APIs are not supported. No migration or deletion.

`make test` uses synthetic fixtures and host mocks (C99, Python 3). `make example` requires `3ds-dev` and builds `build/citro2d.3dsx` and `build/libctru.3dsx`.
