# 3DS Font Loader (3DFL) 2.0

Load Simplified Chinese directly from the console's NAND title `0004009B00014102`. **No SD cache, directory creation, file logs, global font changes, plugin or bundled fonts.** No region or glyph coverage test precedes the NAND request. The other language identifiers are reserved, not enabled. [中文](README.md) · [API](docs/API.md) · [Memory](docs/PERFORMANCE.md)

Add `source/` and `include/` to a devkitPro project, keeping `.c` files compiled as C. Load once after FS and graphics initialization, on the main thread. Serialize calls; the mount name is `fontloader:`. Keep the font alive until all GPU use has finished.

```c
#include "fontloader_3ds.h"

FontLoaderOptions opts = {FONTLOADER_ZH_HANS, 128 * 1024};
FontLoaderReport report;
FontLoader3DS handle = fontloader_open_ex(&opts, &report);
// Check handle.font and handle.source before use. Already relocated.
fontloader_close(&handle);
```

- `fontloader_open()` uses defaults. Only after NAND failure may this interface borrow the system font; `report.status` preserves the original error. Invalid requests do not trigger fallback.
- For public Citro2D APIs use `fontloader_read_raw()` / `fontloader_read_raw_ex`. Pass non-null data to `C2D_FontLoadFromMem`, then `free(raw.data)`. Release the imported font with `C2D_FontFree`.
- Optional single-buffer adapter: add `adapters/citro2d/` and retain [its license](adapters/citro2d/LICENSE.citro2d). Private ABI: verified Citro2D 1.6.0 (`-DFONTLOADER_C2D_ABI=10600`) or 1.7.0 (`10700`) only. Use `fontloader_c2d_load(&opts, &report)` and **only** `fontloader_c2d_free(font)`. On NULL, use default text explicitly. See [example](examples/citro2d/main.c).
- The portable `fontloader_load` decoder takes a binary stream at offset zero and an allocator pair. Close the stream yourself. Release successful data with the matching deallocator.

Options may be NULL. `buffer_size=0` requests 128 KiB. Smaller buffers are tried down to 512 bytes if needed. Diagnostics are returned in memory only. Older 3DFC and NSC1 files are never read, moved, modified or removed. Without the installed title and read permission, Chinese text may be incomplete.

`make test` requires a C99 compiler, Make and Python 3. `make example` and `make example-single` use devkitPro `3ds-dev`. No proprietary assets are included. Core [MIT](LICENSE); the optional Citro2D adapter has a separate zlib license.
