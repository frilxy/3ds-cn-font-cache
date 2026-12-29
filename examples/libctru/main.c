// SPDX-License-Identifier: MIT
#include <3ds.h>
#include "fontcache_3ds.h"

int main(void) {
    gfxInitDefault();
    consoleInit(GFX_TOP, NULL);
    const FontCacheOptions options = {"libctru-demo", 0, FONTCACHE_ZH_HANS};
    FontCacheReport report;
    FontCache3DS cn = fontcache_open_ex(&options, &report);
    printf("3DFC %s\nsource: %s\ncache: %s\ntitle: %s\nsave: %s\nlog: %s\n",
           FONTCACHE_VERSION, fontcache_source_name(cn.source),
           fontcache_status_name(report.cache), fontcache_status_name(report.title),
           fontcache_status_name(report.save), fontcache_status_name(report.log));
    if (cn.font) printf("U+4E2D index: %d\n", fontGlyphIndexFromCodePoint(cn.font, 0x4e2d));
    printf("START: exit\n");
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        gspWaitForVBlank();
    }
    fontcache_close(&cn);
    gfxExit();
    return 0;
}
