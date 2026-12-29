#pragma once
#include <3ds.h>
typedef struct C2D_Font_s *C2D_Font;
typedef struct { void *data; uint32_t size, fmt, width, height; } C3D_Tex;
enum { GPU_LINEAR, GPU_CLAMP_TO_BORDER };
static inline void C3D_TexSetFilter(C3D_Tex *t, int a, int b) { (void)t; (void)a; (void)b; }
static inline void C3D_TexSetWrap(C3D_Tex *t, int a, int b) { (void)t; (void)a; (void)b; }
