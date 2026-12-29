CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Werror -std=c99
SOURCES := source/fontcache.c source/fontcache_cache.c source/fontcache_3ds.c
HEADERS := include/fontcache.h include/fontcache_3ds.h source/internal.h
.PHONY: test example
test: build/test
	@python3 -c 'import pathlib, subprocess, tempfile; d = tempfile.TemporaryDirectory(); subprocess.run([pathlib.Path("build/test").resolve()], cwd=d.name, check=True); d.cleanup()'

build/test: $(SOURCES) $(HEADERS) tests/test.c tests/mock/3ds.h tests/mock/3ds/font.h
	mkdir -p build
	$(CC) $(CFLAGS) -Iinclude -Itests/mock $(SOURCES) tests/test.c -o $@

# Separate from the native test build. Requires devkitPro's 3ds-dev group.
example: build/citro2d.3dsx build/libctru.3dsx

build/%.3dsx: examples/%/main.c $(SOURCES) $(HEADERS)
	test -n "$(DEVKITARM)" && test -n "$(DEVKITPRO)"
	mkdir -p build
	$(DEVKITARM)/bin/arm-none-eabi-gcc -O2 -Wall -std=gnu11 -D__3DS__ -DARM11 \
		-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -mfpu=vfp \
		-Iinclude -I$(DEVKITPRO)/libctru/include -L$(DEVKITPRO)/libctru/lib \
		-specs=3dsx.specs $(SOURCES) $< \
		-lcitro2d -lcitro3d -lctru -lm -o build/$*.elf
	$(DEVKITPRO)/tools/bin/3dsxtool build/$*.elf $@
