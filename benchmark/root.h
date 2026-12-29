// Force-included only in this benchmark. All 3DFC path macros use this root.
#include "fontcache.h"
#undef FONTCACHE_ROOT
#define FONTCACHE_ROOT "sdmc:/3ds/3dfc-bench/scratch"
#define BENCH_DIR "sdmc:/3ds/3dfc-bench"
#ifdef BENCH_SWEEP
extern unsigned bench_io_size;
#define FONTCACHE_IO_SIZE bench_io_size
#endif
