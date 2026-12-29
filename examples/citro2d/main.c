// Drop into a devkitPro Citro2D template. START exits.
#include <3ds.h>
#include <citro2d.h>
#include <stdlib.h>
#include "fontloader_3ds.h"
#ifdef FONTLOADER_C2D_ABI
#include "fontloader_c2d.h"
#endif

int main(void) {
    gfxInitDefault();
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) goto graphics;
    if (!C2D_Init(C2D_DEFAULT_MAX_OBJECTS)) goto renderer;
    C2D_Prepare();
    C3D_RenderTarget *screen = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    C2D_TextBuf buf = C2D_TextBufNew(128);
    const FontLoaderOptions options = {FONTLOADER_ZH_HANS, 0};
    FontLoaderReport report;
#ifdef FONTLOADER_C2D_ABI
    C2D_Font font = fontloader_c2d_load(&options, &report);
#else
    FontLoaderData raw = fontloader_read_raw_ex(&options, &report);
    C2D_Font font = raw.data ? C2D_FontLoadFromMem(raw.data, raw.size) : NULL;
    free(raw.data); // Citro2D owns a separate, relocated copy.
#endif
    if (screen && buf) {
        C2D_Text text;
        const char *message = font ? "简体中文：直接读取系统字库" : "System fallback / START";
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

    }
    if (buf) C2D_TextBufDelete(buf);
    C2D_Fini();
    C3D_Fini();
#ifdef FONTLOADER_C2D_ABI
    fontloader_c2d_free(font);
#else
    if (font) C2D_FontFree(font);
#endif
    goto graphics;
renderer:
    C3D_Fini();
graphics:
    gfxExit();
    return 0;
}
