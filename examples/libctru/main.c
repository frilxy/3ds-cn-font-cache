// SPDX-License-Identifier: MIT
#include <3ds.h>
#include "fontloader_3ds.h"

int main(void) {
    gfxInitDefault();
    consoleInit(GFX_TOP, NULL);
    const FontLoaderOptions options = {FONTLOADER_ZH_HANS, 0};
    FontLoaderReport report;
    FontLoader3DS cn = fontloader_open_ex(&options, &report);
    printf("3DFL %s\nsource: %s\nstatus: %s\nfont: %lu B\nbuffer: %lu B\ntime: %lu ms\n",
           FONTLOADER_VERSION, fontloader_source_name(cn.source),
           fontloader_status_name(report.status), (unsigned long)report.font_size,
           (unsigned long)report.buffer_size, (unsigned long)report.elapsed_ms);
    if (cn.font) printf("U+4E2D index: %d\n", fontGlyphIndexFromCodePoint(cn.font, 0x4e2d));
    printf("START: exit\n");
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        gspWaitForVBlank();
    }
    fontloader_close(&cn);
    gfxExit();
    return 0;
}
