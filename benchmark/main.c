// SPDX-License-Identifier: MIT
#include <3ds.h>
#include <citro2d.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include "fontcache_c2d.h"

#define CACHE FONTCACHE_CACHE_DIR "/zh-Hans.3dfc"
#define ROWS 64
typedef struct {
    const char *mode;
    unsigned round, us, before, loaded, after, largest, mapped, count, hash, kib;
    FontCacheReport r;
} Sample;
static Sample samples[ROWS];
static unsigned used, model=255, region=255;
#ifdef BENCH_SWEEP
unsigned bench_io_size = 32768;
#endif
static volatile unsigned largest;
static volatile int watching;
void *__real_malloc(size_t size);
void *__wrap_malloc(size_t size) {
    if (watching && size>largest) largest=size;
    return __real_malloc(size);
}

// Keep source probing, CRC, glyph lookup, release and CSV writes outside timing.
static const uint16_t probe[]=u"触摸下屏进入菜单返回继续游戏创建读取快照重置保存取消确认下载队列扫码输入网址接收文件管理软件设置结束";
static unsigned measure(const char *mode, unsigned round, unsigned flags) {
    Sample *s=&samples[used++];
    s->mode=mode; s->round=round; s->kib=FONTCACHE_IO_SIZE/1024;
    int shared=!strcmp(mode,"shared"), official=!strcmp(mode,"citro2d");
    FontCacheOptions o={"bench",flags,FONTCACHE_ZH_HANS};
    C2D_Font font=NULL;
    s->before=linearSpaceFree();
    largest=0; watching=1;
    u64 start=svcGetSystemTick();
    if (shared) s->r.source=fontGetSystemFont()?FONTCACHE_SYSTEM:FONTCACHE_NONE;
    else if (official) {
        font=C2D_FontLoadSystem(CFG_REGION_CHN);
        s->r.source=font?FONTCACHE_TITLE:FONTCACHE_NONE;
    } else font=fontcache_c2d_load(&o,&s->r);
    u64 ticks=svcGetSystemTick()-start;
    watching=0; s->largest=largest; s->us=(unsigned)(ticks*1000000ULL/SYSCLOCK_ARM11);
    s->loaded=linearSpaceFree();
    if (font || (shared && s->r.source==FONTCACHE_SYSTEM)) {
        FINF_s *info=C2D_FontGetInfo(font);
        TGLP_s *t=info->tglp;
        s->hash=fontcache_crc32(t->sheetData,(size_t)t->sheetSize*t->nSheets);
        for (int i=0;probe[i];++i) {
            int glyph=C2D_FontGlyphIndexFromCodePoint(font,probe[i]);
            s->count++;
            if (glyph>=0 && glyph!=info->alterCharIndex) s->mapped++;
        }
        if (official) C2D_FontFree(font);
        else if (font) fontcache_c2d_free(font);
    }
    s->after=linearSpaceFree();
    printf("%-10s %4ums  %s %u/%u\n",mode,s->us/1000,fontcache_source_name(s->r.source),s->mapped,s->count);
    return s->us;
}

static int report(void) {
    FILE *f=fopen(BENCH_DIR "/results.csv","wb");
    if (!f) return 0;
    fprintf(f,"model,region,round,mode,us,source,cache,title,save,log,mount_rc,linear_used,linear_residual,largest_malloc,mapped,probes,sheet_crc,buffer_kib\n");
    for (unsigned i=0;i<used;i++) {
        Sample *s=&samples[i]; FontCacheReport *r=&s->r;
        fprintf(f,"%u,%u,%u,%s,%u,%s,%s,%s,%s,%s,%08lX,%d,%d,%u,%u,%u,%08X,%u\n",
            model,region,s->round,s->mode,s->us,fontcache_source_name(r->source),
            fontcache_status_name(r->cache),fontcache_status_name(r->title),
            fontcache_status_name(r->save),fontcache_status_name(r->log),
            (unsigned long)(uint32_t)r->mount_result,(int)s->before-(int)s->loaded,
            (int)s->before-(int)s->after,s->largest,s->mapped,s->count,s->hash,s->kib);
    }
    int ok=!ferror(f); return !fclose(f) && ok;
}

static int proceed(void) {
    if (!aptMainLoop()) return 0;
    hidScanInput(); return !(hidKeysDown()&KEY_START);
}
int main(void) {
    gfxInitDefault(); consoleInit(GFX_TOP,NULL);
    int cfg=R_SUCCEEDED(cfguInit()); u8 m=255,reg=255;
    if (cfg) { CFGU_GetSystemModel(&m); CFGU_SecureInfoGetRegion(&reg); }
    model=m; region=reg;
    printf("3DFC %s %uK / model %u region %u\nSTART: stop after current round\n",FONTCACHE_VERSION,(unsigned)FONTCACHE_IO_SIZE/1024,model,region);
    mkdir("sdmc:/3ds",0777); mkdir(BENCH_DIR,0777);
    const unsigned quiet=FONTCACHE_NO_LOG, direct=quiet|FONTCACHE_NO_CACHE;
    unsigned d=0,h=0,build=0,n=0;
    measure("shared",0,quiet);
    // This directory belongs exclusively to this benchmark. Refuse stale data.
    struct stat st;
    if (!stat(CACHE,&st) || !stat(CACHE ".tmp",&st) || !stat(CACHE ".bak",&st)) {
        puts("Scratch not empty; move it first."); goto finish;
    }
    for (unsigned i=1;i<=6 && proceed();++i) {
        if (i>1 && remove(CACHE) && errno!=ENOENT) break;
        if (i&1) d+=measure("direct",i,direct);
        build+=measure("create",i,quiet);
        Sample *c=&samples[used-1];
        if (c->r.save!=FONTCACHE_OK) { puts("Cannot create cache."); break; }
        if (!(i&1)) h+=measure("hit",i,quiet);
        if (!(i&1)) d+=measure("direct",i,direct);
        if (i&1) h+=measure("hit",i,quiet);
        ++n;
        if (cfg && reg!=CFG_REGION_CHN && reg!=255) measure("citro2d",i,quiet);
        if (i<=3) {
            measure("direct_log",i,FONTCACHE_NO_CACHE);
            measure("hit_log",i,0);
            measure("only",i,FONTCACHE_CACHE_ONLY|quiet);
            if (remove(CACHE)) break;
            measure("create_log",i,0);
        }
#ifdef BENCH_SWEEP
        // Alternate the order of 64, 128 and 256 KiB direct reads. Leave the
        // production 32 KiB loader in place for all the other modes.
        for (unsigned j=0;j<3;j++) {
            bench_io_size=(64u*1024)<<((i+j)%3);
            measure("direct",i,direct);
        }
        bench_io_size=32768;
#endif
    }
    if (n) remove(CACHE);
    if (!report()) puts("CSV write failed");
    else puts("sdmc:/3ds/3dfc-bench/results.csv");
    if (n) printf("%u rounds: mean ms\nDirect %u / create %u / hit %u\n",n,d/n/1000,build/n/1000,h/n/1000);
finish:
    puts("Done. START to exit.");
    while (proceed()) gspWaitForVBlank();
    if (cfg) cfguExit();
    gfxExit(); return 0;
}
