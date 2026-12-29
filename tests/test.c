// Synthetic, single-glyph CFNT. No system files needed.
#include "cnfont.h"
#undef NDEBUG
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static unsigned char data[256];
static unsigned opens;
static int mode;
static const char *cache = "test-nsc1.bin";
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
static FILE *source(void *ctx) {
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
static void expect(CnFont f, CnFontSource status) {
    assert(f.source == status);
    if (status == CNFONT_NONE) assert(!f.data && !f.size);
    else assert(f.data && f.size==sizeof data && !memcmp(data,f.data,f.size));
    free(f.data);
}
static void *fail_alloc(size_t n) { (void)n; return NULL; }
int main(void) {
    fixture();
    CnFontIO io = {malloc,free,source,&opens};
    remove(cache);
    mode=2; expect(cnfont_load(&io,cache),CNFONT_CREATED);
    assert(opens==1);
    mode=0; expect(cnfont_load(&io,cache),CNFONT_HIT);
    assert(opens==1); // no title access on a warm load
    FILE *f=fopen(cache,"r+b"); assert(f);
    unsigned char hdr[12]; assert(fread(hdr,1,12,f)==12);
    assert(!memcmp(hdr,"NSC1\0\1\0\0",8));
    fseek(f,12+130,SEEK_SET); fputc(1,f); fclose(f);
    expect(cnfont_load(&io,cache),CNFONT_NONE);
    mode=1; expect(cnfont_load(&io,cache),CNFONT_CREATED);
    f=fopen(cache,"wb"); assert(f); fwrite(hdr,1,12,f); fclose(f);
    expect(cnfont_load(&io,cache),CNFONT_CREATED);
    expect(cnfont_load(&io,"missing-dir/cache"),CNFONT_VOLATILE);
    mode=3; expect(cnfont_load(&io,NULL),CNFONT_VOLATILE);
    mode=4; expect(cnfont_load(&io,NULL),CNFONT_NONE);
    mode=5; expect(cnfont_load(&io,NULL),CNFONT_NONE);
    mode=6; expect(cnfont_load(&io,NULL),CNFONT_VOLATILE);
    mode=1; put(248,240); expect(cnfont_load(&io,NULL),CNFONT_NONE); // cyclic CMAP
    put(248,0); put(80,255); expect(cnfont_load(&io,NULL),CNFONT_NONE);
    io.alloc=fail_alloc; expect(cnfont_load(&io,cache),CNFONT_NONE);
    remove(cache);
    puts("OK: raw, LZ11, NSC1 reuse, rebuild, fallbacks and malformed input");
}
