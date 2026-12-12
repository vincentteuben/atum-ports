CC ?= cc
AARCH64_CC ?= aarch64-linux-gnu-gcc
CFLAGS = -std=c99 -O2 -Wall -Wextra -Werror -Iinclude -Ivendor/include -Ibuild
CORE = src/flame512.c vendor/src/spark.c vendor/src/transfer.c

.PHONY: host aarch64 clean
host: build/check-host
	./build/check-host

aarch64: build/check-aarch64
	qemu-aarch64 ./build/check-aarch64

build:
	mkdir -p build

build/flame.rgb565: vendor/tools/make_flame_fixture.mjs | build
	node $< $@

build/fixture.h: build/flame.rgb565 tools/embed.py
	python3 tools/embed.py $< $@

build/check-host: test/check.c $(CORE) include/flame512.h build/fixture.h
	$(CC) $(CFLAGS) test/check.c $(CORE) -o $@

build/check-aarch64: test/check.c $(CORE) include/flame512.h build/fixture.h
	$(AARCH64_CC) $(CFLAGS) -static test/check.c $(CORE) -o $@

clean:
	rm -rf build
