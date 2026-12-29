// Drop into a devkitPro Citro2D template. START exits.
#include <3ds.h>
#include <citro2d.h>
#include <stdlib.h>
#include "fontcache_3ds.h"
#ifdef FONTCACHE_C2D_ABI
#include "fontcache_c2d.h"
#endif

int main(void) {
    gfxInitDefault();
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) goto graphics;
    if (!C2D_Init(C2D_DEFAULT_MAX_OBJECTS)) goto renderer;
    C2D_Prepare();
    C3D_RenderTarget *screen = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    C2D_TextBuf buf = C2D_TextBufNew(128);
    const FontCacheOptions options = {"citro2d-demo", 0, FONTCACHE_ZH_HANS};
    FontCacheReport report;
#ifdef FONTCACHE_C2D_ABI
    C2D_Font font = fontcache_c2d_load(&options, &report);
#else
    FontCacheData raw = fontcache_read_raw_ex(&options, &report);
    C2D_Font font = raw.data ? C2D_FontLoadFromMem(raw.data, raw.size) : NULL;
    free(raw.data); // Citro2D owns a separate, relocated copy.
#endif
    if (screen && buf) {
        C2D_Text text;
        const char *message = !font ? "System fallback / START" :
            report.source == FONTCACHE_CACHE ? "简体中文：缓存命中" :
            report.save == FONTCACHE_OK ? "简体中文：已建立缓存" : "简体中文：仅本次使用";
        if (font) C2D_TextFontParse(&text, font, buf, message);
        else C2D_TextParse(&text, buf, message);
        C2D_TextOptimize(&text);
        while (aptMainLoop()) {
            hidScanInput();
            if (hidKeysDown() & KEY_START) break;
            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            C2D_TargetClear(screen, C2D_Color32(20, 28, 40, 255));
            C2D_SceneBegin(screen);
            C2D_DrawText(&text, C2D_WithColor, 12, 96, 0, 0.65f, 0.65f, 0xffffffffu);
            C3D_FrameEnd(0);
        }
        C3D_FrameSync();
    }
    if (buf) C2D_TextBufDelete(buf);
#ifdef FONTCACHE_C2D_ABI
    fontcache_c2d_free(font);
#else
    if (font) C2D_FontFree(font);
#endif
    C2D_Fini();
renderer:
    C3D_Fini();
graphics:
    gfxExit();
    return 0;
}
