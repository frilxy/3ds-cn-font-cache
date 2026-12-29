CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Werror -std=c99
SOURCES := source/fontcache.c source/fontcache_cache.c source/fontcache_3ds.c
HEADERS := include/fontcache.h include/fontcache_3ds.h source/internal.h source/bridge.h source/crc32_table.inc
C2D := adapters/citro2d/fontcache_c2d.c
TESTS := build/test build/test-tiny build/test-boundary
.PHONY: test example example-single
test: $(TESTS)
	@for bin in $^; do python3 -c 'import pathlib, subprocess, sys, tempfile; d = tempfile.TemporaryDirectory(); subprocess.run([pathlib.Path(sys.argv[1]).resolve()], cwd=d.name, check=True); d.cleanup()' $$bin || exit 1; done

build/test-tiny: EXTRA := -DFONTCACHE_IO_SIZE=0 -DFONTCACHE_SMALL_CRC
build/test-boundary: EXTRA := -DFONTCACHE_IO_SIZE=1
$(TESTS): $(SOURCES) $(HEADERS) $(C2D) include/fontcache_c2d.h tests/test.c tests/mock/3ds.h tests/mock/3ds/font.h tests/mock/citro2d.h
	mkdir -p build
	$(CC) $(CFLAGS) $(EXTRA) -DFONTCACHE_C2D_ABI=10700 -Iinclude -Itests/mock $(SOURCES) $(C2D) tests/test.c -o $@

# Separate from the native test build. Requires devkitPro's 3ds-dev group.
example: build/citro2d.3dsx build/libctru.3dsx

example-single: build/citro2d-single.3dsx

build/citro2d-single.3dsx: examples/citro2d/main.c $(SOURCES) $(HEADERS) $(C2D) include/fontcache_c2d.h
	mkdir -p build
	@set -e; version=$$(dkp-pacman -Q citro2d | cut -d' ' -f2); \
	case "$$version" in 1.6.0-*) abi=10600;; 1.7.0-*) abi=10700;; \
	*) echo "Unsupported Citro2D: $$version; use make example"; exit 1;; esac; \
	echo "Citro2D $$version (ABI $$abi)"; \
	$(DEVKITARM)/bin/arm-none-eabi-gcc -O2 -Wall -std=gnu11 -D__3DS__ -DARM11 \
		-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -mfpu=vfp \
		-Iinclude -I$(DEVKITPRO)/libctru/include -L$(DEVKITPRO)/libctru/lib \
		-specs=3dsx.specs -DFONTCACHE_C2D_ABI=$$abi $(SOURCES) $(C2D) $< \
		-lcitro2d -lcitro3d -lctru -lm -o build/citro2d-single.elf
	$(DEVKITPRO)/tools/bin/3dsxtool build/citro2d-single.elf $@

build/%.3dsx: examples/%/main.c $(SOURCES) $(HEADERS)
	test -n "$(DEVKITARM)" && test -n "$(DEVKITPRO)"
	mkdir -p build
	$(DEVKITARM)/bin/arm-none-eabi-gcc -O2 -Wall -std=gnu11 -D__3DS__ -DARM11 \
		-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -mfpu=vfp \
		-Iinclude -I$(DEVKITPRO)/libctru/include -L$(DEVKITPRO)/libctru/lib \
		-specs=3dsx.specs $(SOURCES) $< \
		-lcitro2d -lcitro3d -lctru -lm -o build/$*.elf
	$(DEVKITPRO)/tools/bin/3dsxtool build/$*.elf $@
