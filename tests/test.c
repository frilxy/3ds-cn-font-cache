// Synthetic, single-glyph CFNT. No system files needed.
#include <3ds.h>
#include "fontcache_3ds.h"
#include "fontcache_c2d.h"
#include "../source/bridge.h"
#include <sys/stat.h>
#undef NDEBUG
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static unsigned char data[256];
static unsigned opens;
static int mode;
#define CACHE "zh-Hans.3dfc"
static unsigned mounts, unmounts;
static int deny;
static CFNT_s system_font;
Result romfsMountFromTitle(u64 id, int media, const char *name) {
    assert(id == UINT64_C(0x0004009B00014102) && media == MEDIATYPE_NAND);
    assert(!strcmp(name, "fontcache"));
    ++mounts;
    return deny ? -1 : 0;
}
void romfsUnmount(const char *name) { assert(!strcmp(name, "fontcache")); ++unmounts; }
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
CFNT_s *fontGetSystemFont(void) { return &system_font; }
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
static FILE *source(void *ctx, const FontCacheSpec *spec) {
    assert(!strcmp(spec->tag, "zh-Hans"));
    assert(ctx == &opens);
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
static void expect(FontCacheData f, FontCacheSource status) {
    assert(f.source == status);
    if (status == FONTCACHE_NONE) assert(!f.data && !f.size);
    else assert(f.data && f.size==sizeof data && !memcmp(data,f.data,f.size));
    free(f.data);
}
static void *fail_alloc(size_t n) { (void)n; return NULL; }
static void overwrite(long at, int value) {
    FILE *f = fopen(CACHE,"r+b"); assert(f);
    assert(!fseek(f, at, SEEK_SET)); assert(fputc(value,f) == value); assert(!fclose(f));
}

static void core(void) {
    FontCacheIO io = {malloc,free,source,&opens};
    FontCacheReport r;
    FontCacheOptions o = {0};
    assert(fontcache_crc32("123456789",9) == 0xcbf43926u);
    mode=2; expect(fontcache_load(&io,".",NULL,&r),FONTCACHE_TITLE);
    assert(r.cache==FONTCACHE_MISSING && r.save==FONTCACHE_OK && opens==1);
    FILE *f=fopen(CACHE,"rb"); assert(f);
    unsigned char h[32]; assert(fread(h,1,32,f)==32); fclose(f);
    assert(!memcmp(h,"3DFC\1\0\x20\0\x02\x41\x01\0\x9b\0\x04\0\0\1\0\0",20));
    assert(!memcmp(h+24,"\0\0\0\0\0\0\0\0",8));
    mode=0; expect(fontcache_load(&io,".",NULL,&r),FONTCACHE_CACHE);
    assert(opens==1 && r.title==FONTCACHE_SKIP && r.save==FONTCACHE_SKIP);
    overwrite(32+130,1);
    o.flags=FONTCACHE_CACHE_ONLY;
    expect(fontcache_load(&io,".",&o,&r),FONTCACHE_NONE);
    assert(opens==1 && r.cache==FONTCACHE_CRC_ERROR);
    mode=1; expect(fontcache_load(&io,".",NULL,&r),FONTCACHE_TITLE);
    assert(r.save==FONTCACHE_OK && r.cache==FONTCACHE_CRC_ERROR);
    overwrite(8,0);
    expect(fontcache_load(&io,".",NULL,&r),FONTCACHE_TITLE);
    assert(r.cache==FONTCACHE_WRONG_TITLE);
    overwrite(4,2);
    o.flags=FONTCACHE_FORCE_REFRESH;
    expect(fontcache_load(&io,".",&o,&r),FONTCACHE_TITLE);
    assert(r.cache==FONTCACHE_NEWER_FORMAT && r.save==FONTCACHE_SKIP);
    expect(fontcache_load(&io,".",NULL,&r),FONTCACHE_TITLE);
    assert(r.cache==FONTCACHE_NEWER_FORMAT);
    overwrite(4,1); overwrite(24,1);
    expect(fontcache_load(&io,".",NULL,&r),FONTCACHE_TITLE);
    assert(r.cache==FONTCACHE_UNSUPPORTED && r.save==FONTCACHE_SKIP);
    overwrite(24,0);
    assert(!rename(CACHE,CACHE ".bak"));
    expect(fontcache_load(&io,".",NULL,&r),FONTCACHE_CACHE);
    assert(r.recovered);
    mode=0; expect(fontcache_load(&io,".",&o,&r),FONTCACHE_NONE);
    expect(fontcache_load(&io,".",NULL,&r),FONTCACHE_CACHE);
    mode=1; expect(fontcache_load(&io,"missing-dir",NULL,&r),FONTCACHE_TITLE);
    assert(r.save==FONTCACHE_WRITE_ERROR);
    o.flags=FONTCACHE_NO_CACHE; expect(fontcache_load(&io,".",&o,&r),FONTCACHE_TITLE);
    assert(r.save==FONTCACHE_SKIP && r.cache==FONTCACHE_SKIP);
    o.flags|=FONTCACHE_CACHE_ONLY; expect(fontcache_load(&io,".",&o,&r),FONTCACHE_NONE);
    assert(r.request==FONTCACHE_BAD_OPTIONS);
    mode=3; expect(fontcache_load(&io,NULL,NULL,&r),FONTCACHE_TITLE);
    mode=4; expect(fontcache_load(&io,NULL,NULL,&r),FONTCACHE_NONE);
    assert(r.title==FONTCACHE_LZ11_ERROR);
    mode=5; expect(fontcache_load(&io,NULL,NULL,&r),FONTCACHE_NONE);
    mode=6; expect(fontcache_load(&io,NULL,NULL,&r),FONTCACHE_TITLE);
    mode=1; put(248,240); expect(fontcache_load(&io,NULL,NULL,&r),FONTCACHE_NONE);
    assert(r.title==FONTCACHE_CFNT_ERROR);
    put(248,0); put(80,255); expect(fontcache_load(&io,NULL,NULL,&r),FONTCACHE_NONE);
    put(80,128); io.alloc=fail_alloc; expect(fontcache_load(&io,".",NULL,&r),FONTCACHE_NONE);
    assert(r.cache==FONTCACHE_ALLOC_ERROR && r.title==FONTCACHE_SKIP);
}

static void check_log(const char *name, const char *text) {
    FILE *f=fopen(name,"rb"); assert(f);
    char log[2049]={0}; assert(fread(log,1,sizeof log,f)<sizeof log);
    fclose(f); assert(strstr(log,text));
}

static void adapter(void) {
    assert(!mkdir("sdmc:",0700)); assert(!mkdir("fontcache:",0700));
    FILE *f=fopen("fontcache:/cbf_zh-Hans-CN.bcfnt.lz","wb"); assert(f);
    assert(fwrite(data,1,sizeof data,f)==sizeof data); fclose(f);
    FontCacheOptions o = {"first",0,FONTCACHE_ZH_HANS};
    FontCacheReport r;
    expect(fontcache_read_raw_ex(&o,&r),FONTCACHE_TITLE);
    assert(mounts==1 && unmounts==1 && r.save==FONTCACHE_OK && r.log==FONTCACHE_OK);
    deny=1; o.app_id="second";
    FontCache3DS cn=fontcache_open_ex(&o,&r);
    assert(cn.source==FONTCACHE_CACHE && cn.font->signature==0x554e4643 && mounts==1);
    fontcache_close(&cn); fontcache_close(&cn);
    check_log(FONTCACHE_LOG_DIR "/first.log","source=title");
    check_log(FONTCACHE_LOG_DIR "/second.log","source=cache");
    o.app_id="../oops"; o.flags=FONTCACHE_NO_CACHE;
    cn=fontcache_open_ex(&o,&r);
    assert(cn.font==&system_font && r.title==FONTCACHE_MOUNT_ERROR && r.mount_result==-1);
    fontcache_close(&cn);
    check_log(FONTCACHE_LOG_DIR "/00000000000004D2.log","source=system");
    o.flags=FONTCACHE_NO_LOG; o.app_id="off";
    expect(fontcache_read_raw_ex(&o,&r),FONTCACHE_CACHE);
    assert(r.log==FONTCACHE_SKIP && !fopen(FONTCACHE_LOG_DIR "/off.log","rb"));
    o.language=FONTCACHE_KO; cn=fontcache_open_ex(&o,&r);
    assert(!cn.font && r.request==FONTCACHE_UNSUPPORTED && mounts==2);
    o.language=FONTCACHE_ZH_HANS; o.flags=0;
    assert(!mkdir(FONTCACHE_LOG_DIR "/off.log",0700));
    expect(fontcache_read_raw_ex(&o,&r),FONTCACHE_CACHE);
    assert(r.log==FONTCACHE_OPEN_ERROR);
}

static FontCacheStatus reject(CFNT_s *font, void *ctx) {
    assert(font==linear && !ctx);
    return FONTCACHE_ALLOC_ERROR;
}

static void single_buffer(void) {
    FontCacheOptions o={"single",0,FONTCACHE_ZH_HANS};
    FontCacheReport r;
    unsigned before=allocations;
    for (int i=0;i<3;i++) {
        C2D_Font font=fontcache_c2d_load(&o,&r);
        assert(font && linear && r.source==FONTCACHE_CACHE);
        assert(allocations==before+(unsigned)i+1 && fixes==allocations);
        fontcache_c2d_free(font);
        assert(!linear);
    }
    check_log(FONTCACHE_LOG_DIR "/single.log","api=citro2d");
    fc_bind_linear(&o,&r,reject,NULL);
    assert(!linear && r.source==FONTCACHE_NONE && r.request==FONTCACHE_ALLOC_ERROR);
    fail_linear=1;
    assert(!fontcache_c2d_load(&o,&r) && r.cache==FONTCACHE_ALLOC_ERROR);
    fail_linear=0;
    o.flags=FONTCACHE_NO_CACHE;
    assert(!fontcache_c2d_load(&o,&r) && r.source==FONTCACHE_NONE && !linear);
    fontcache_c2d_free(NULL);
}

int main(void) {
    fixture(); core(); adapter(); single_buffer();
    puts("OK: 3DFC v1, CRC32, LZ11, recovery, cross-app reuse, fallback and logs");
}
