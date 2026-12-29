#pragma once
#include <3ds/font.h>
#include <stdlib.h>
typedef uint64_t u64;
typedef int32_t Result;
#define MEDIATYPE_NAND 0
#define R_FAILED(x) ((x) < 0)
#define R_SUCCEEDED(x) ((x) >= 0)
Result romfsMountFromTitle(u64 id, int media, const char *name);
void romfsUnmount(const char *name);
static inline int envIsHomebrew(void) { return 0; }
static inline Result APT_GetProgramID(u64 *id) { *id = 1234; return 0; }
static inline u64 osGetTime(void) { static u64 ticks; return ++ticks; }
static inline void *linearMemAlign(size_t n, size_t a) { (void)a; return malloc(n); }
static inline void linearFree(void *p) { free(p); }
