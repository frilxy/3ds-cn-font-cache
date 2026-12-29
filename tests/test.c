// Synthetic, single-glyph CFNT. No system files needed.
#include <3ds.h>
#include "fontloader_3ds.h"
#include "fontloader_c2d.h"
#include "../source/bridge.h"
#include <sys/stat.h>
#undef NDEBUG
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#undef fopen
#undef malloc

static unsigned char data[256];
static unsigned opens;
static int mode;
static unsigned shared_queries;
static unsigned mounts, unmounts;
static int deny;
static CFNT_s system_font;
Result romfsMountFromTitle(u64 id, int media, const char *name) {
    assert(id == UINT64_C(0x0004009B00014102) && media == MEDIATYPE_NAND);
    assert(!strcmp(name, "fontloader"));
    ++mounts;
    return deny ? -1 : 0;
}
void romfsUnmount(const char *name) { assert(!strcmp(name, "fontloader")); ++unmounts; }
static void *linear;
static unsigned allocations, fixes;
static int fail_linear;
void *linearMemAlign(size_t n, size_t a) {
    assert(!linear && n==sizeof data && a==128);
    if (fail_linear) return NULL;
    ++allocations;
    return linear = malloc(n);
}
void linearFree(void *p) {
    assert(p && p==linear);
    free(p);
    linear=NULL;
}
void fontFixPointers(CFNT_s *font) {
    static TGLP_s sheet;
    assert(font==linear && !memcmp(font,data,sizeof data));
    ++fixes;
    sheet=(TGLP_s){7,1,11,8,8,32,(uint8_t *)font+128};
    font->finf.tglp=&sheet;
}
CFNT_s *fontGetSystemFont(void) { ++shared_queries; return &system_font; }
static void put(unsigned pos, uint32_t n) {
    for (unsigned i = 0; i < 4; ++i) data[pos+i] = (uint8_t)(n >> (8*i));
}
static void fixture(void) {
    memcpy(data,"CFNT",4); put(4,0x14feff); put(8,0x03000000); put(12,256); put(16,4);
    memcpy(data+20,"FINF",4); put(24,32); put(36,60); put(40,220); put(44,240);
    memcpy(data+52,"TGLP",4); put(56,160); put(60,0x07070707); put(64,32);
    put(68,0x000b0001); put(72,0x00010001); put(76,0x00080008); put(80,128);
    memcpy(data+212,"CWDH",4); put(216,20);
    memcpy(data+232,"CMAP",4); put(236,24); put(240,0x4e2d4e2d);
}
static FILE *source(void) {
    ++opens;
    if (mode == 0) return NULL;
    FILE *f = tmpfile(); assert(f);
    if (mode == 1) fwrite(data,1,sizeof data,f);
    if (mode == 2 || mode == 3) {
        if (mode == 2) fwrite("\x11\0\x01\0",1,4,f);
        else fwrite("\x11\0\0\0\0\x01\0\0",1,8,f);
        for (unsigned i=0;i<sizeof data;i+=8) {
            fputc(0,f); fwrite(data+i,1,8,f);
        }
    }
    if (mode == 4) fwrite("\x11\0\1\0\x80\x20\0",1,7,f); // invalid backward distance
    if (mode == 5) fwrite("\x11\0\1\0\x80\x10",1,6,f); // truncated long token
    if (mode == 6) { // overlapping copies in the texture area
        fwrite("\x11\0\1\0",1,4,f);
        for (unsigned i=0;i<80;i+=8) { fputc(0,f); fwrite(data+i,1,8,f); }
        fputc(4,f); fwrite(data+80,1,5,f); // 5 literals, then 127 zeroes
        fputc(6,f); fputc(0xe0,f); fputc(0,f); fwrite(data+212,1,2,f);
        for (unsigned i=214;i<256;i+=8) { fputc(0,f); fwrite(data+i,1,i==254?2:8,f); }
    }
    rewind(f); return f;
}

// No general filesystem access in the loader: exactly one permitted path/mode.
FILE *test_open(const char *path, const char *access) {
    assert(!strcmp(path, "fontloader:/cbf_zh-Hans-CN.bcfnt.lz"));
    assert(!strcmp(access, "rb"));
    return source();
}

static size_t max_scratch = 256u<<10;
void *test_alloc(size_t n) {
    if (n >= 16384 && n > max_scratch) return NULL;
    return malloc(n);
}

static void expect(FontLoaderData f) {
    assert(f.data && f.size==sizeof data && !memcmp(f.data,data,f.size));
    free(f.data);
}

static void core(void) {
    FontLoaderReport r;
    mode=1;
    expect(fontloader_read_raw_ex(NULL,&r));
    assert(r.source==FONT_SOURCE_NAND && r.buffer_size==0 && r.font_size==256);
    mode=2;
    expect(fontloader_read_raw_ex(NULL,&r));
    assert(r.buffer_size==131072 && r.compressed_size==292);
    mode=3; expect(fontloader_read_raw());
    mode=6;
    const unsigned limits[]={262144,131072,65536,32768,16384,512};
    for (unsigned i=0;i<sizeof limits/sizeof *limits;i++) {
        max_scratch=limits[i];
        FontLoaderOptions o={FONTLOADER_ZH_HANS,262144};
        expect(fontloader_read_raw_ex(&o,&r));
        assert(r.buffer_size==limits[i]);
    }
    max_scratch=262144;
    FontLoaderOptions o={FONTLOADER_ZH_HANS,1};
    expect(fontloader_read_raw_ex(&o,&r));
    assert(r.buffer_size==1);
    for (mode=4;mode<=5;mode++) {
        assert(!fontloader_read_raw_ex(NULL,&r).data && r.status==FONTLOADER_LZ11_ERROR);
    }
    mode=1; put(248,240); // cyclic CMAP
    assert(!fontloader_read_raw_ex(NULL,&r).data && r.status==FONTLOADER_CFNT_ERROR);
    put(248,0); put(80,255);
    assert(!fontloader_read_raw_ex(NULL,&r).data && r.status==FONTLOADER_CFNT_ERROR);
    put(80,128); put(12,0xffffffff);
    assert(!fontloader_read_raw_ex(NULL,&r).data && r.status==FONTLOADER_SIZE_ERROR);
    put(12,256);
    assert(mounts==unmounts && mounts==opens && !shared_queries);
}

static FontLoaderStatus reject(CFNT_s *font, void *ctx) {
    assert(font==linear && !ctx);
    return FONTLOADER_BIND_ERROR;
}

static void adapter(void) {
    FontLoaderReport r;
    unsigned before=mounts;
    for (int lang=FONTLOADER_ZH_HANT;lang<=FONTLOADER_STD;lang++) {
        FontLoaderOptions o={(FontLoaderLanguage)lang,0};
        assert(!fontloader_open_ex(&o,&r).font && r.status==FONTLOADER_UNSUPPORTED);
    }
    FontLoaderOptions invalid={FONTLOADER_ZH_HANS,262145};
    assert(!fontloader_open_ex(&invalid,&r).font && r.status==FONTLOADER_BAD_OPTIONS);
    assert(mounts==before && !shared_queries);
    mode=2;
    for (int i=0;i<4;i++) {
        FontLoader3DS cn=fontloader_open();
        assert(cn.source==FONT_SOURCE_NAND && cn.font==linear);
        assert(cn.font->signature==0x554e4643);
        fontloader_close(&cn); fontloader_close(&cn);
        C2D_Font font=fontloader_c2d_load(NULL,&r);
        assert(font && linear && r.source==FONT_SOURCE_NAND && r.status==FONTLOADER_OK);
        fontloader_c2d_free(font);
        assert(!linear && allocations==fixes);
    }
    assert(mounts==before+8 && unmounts==mounts && !shared_queries);
    fl_bind_linear(NULL,&r,reject,NULL);
    assert(r.status==FONTLOADER_BIND_ERROR && !linear && r.source==FONT_SOURCE_NONE);
    fail_linear=1;
    assert(!fontloader_c2d_load(NULL,&r) && r.status==FONTLOADER_ALLOC_ERROR);
    assert(r.allocation_result && !shared_queries);
    fail_linear=0;
    mode=0;
    FontLoader3DS fallback=fontloader_open_ex(NULL,&r);
    assert(r.status==FONTLOADER_OPEN_ERROR && fallback.font==&system_font);
    assert(r.source==FONT_SOURCE_FALLBACK && shared_queries==1 && mounts==unmounts);
    fontloader_close(&fallback);
    deny=1;
    fallback=fontloader_open_ex(NULL,&r);
    assert(r.status==FONTLOADER_MOUNT_ERROR && r.mount_result==-1 && shared_queries==2);
    assert(mounts==unmounts+1 && !linear);
    fontloader_close(&fallback);
    fontloader_c2d_free(NULL);
}

int main(void) {
    fixture(); core(); adapter();
    puts("OK: NAND first, no SD opens, all buffers, CFNT/LZ11, cleanup and fallback");
}
