CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Werror -std=c99
.PHONY: test
test: build/test
	cd build && ./test

build/test: source/cnfont.c include/cnfont.h tests/test.c
	mkdir -p build
	$(CC) $(CFLAGS) -Iinclude source/cnfont.c tests/test.c -o $@

# Separate from the native test build. Requires devkitPro's 3ds-dev group.
.PHONY: example
example:
	test -n "$(DEVKITARM)" && test -n "$(DEVKITPRO)"
	mkdir -p build
	$(DEVKITARM)/bin/arm-none-eabi-gcc -O2 -Wall -std=gnu11 -D__3DS__ -DARM11 \
		-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -mfpu=vfp \
		-Iinclude -I$(DEVKITPRO)/libctru/include -L$(DEVKITPRO)/libctru/lib \
		-specs=3dsx.specs source/cnfont.c source/cnfont_3ds.c examples/main.c \
		-lcitro2d -lcitro3d -lctru -lm -o build/cnfont.elf
	$(DEVKITPRO)/tools/bin/3dsxtool build/cnfont.elf build/cnfont.3dsx
