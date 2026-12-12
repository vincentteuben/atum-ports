MCU = atmega328p
CC = avr-gcc
CXX = avr-g++
FLAGS = -mmcu=$(MCU) -DF_CPU=16000000UL -Os -Wall -Wextra -Ivendor -Isrc -Ibuild
CFLAGS = $(FLAGS) -std=gnu99
CXXFLAGS = $(FLAGS) -std=gnu++11 -fno-exceptions -fno-rtti
CORE = build/spark-core.o build/transfer-core.o

.PHONY: all spark flame burner check clean
all: spark flame burner
spark: build/spark.hex
flame: build/flame.hex
burner: build/burner.hex

build:
	mkdir -p build

build/oracle.h: tools/generate.py | build
	python3 $< oracle $@

build/spark-core.o: vendor/spark.c vendor/atum.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/transfer-core.o: vendor/transfer.c vendor/transfer.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/kernel.elf: src/kernel.c | build
	$(CC) $(CFLAGS) -nostdlib -Wl,--section-start=.text=0x7000,-e,kernel $< -o $@
	python3 tools/layout.py kernel $@

build/kernel.bin: build/kernel.elf
	avr-objcopy -j .text -O binary $< $@

build/kernel_image.h: build/kernel.bin tools/generate.py
	python3 tools/generate.py kernel $< $@

build/spark.elf: src/main.cpp build/spark-core.o build/oracle.h
	$(CXX) $(CXXFLAGS) -DSTAGE=0 $< build/spark-core.o -o $@

build/flame.elf: src/main.cpp $(CORE) build/oracle.h
	$(CXX) $(CXXFLAGS) -DSTAGE=1 $< $(CORE) -o $@

build/spm.o: src/spm.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build/burner.elf: src/main.cpp src/bootloader.cpp src/bootloader.h src/image.h $(CORE) build/spm.o build/oracle.h build/kernel_image.h
	$(CXX) $(CXXFLAGS) -DSTAGE=2 src/main.cpp src/bootloader.cpp $(CORE) build/spm.o -Wl,--section-start=.bootreset=0x7e00,--section-start=.bootloader=0x7e10 -o $@

build/%.hex: build/%.elf
	python3 tools/layout.py $* $<
	avr-objcopy -O ihex -R .eeprom $< $@
	avr-size $<

check: | build
	cc -std=c99 -Wall -Wextra -Ivendor -c vendor/spark.c -o build/host-spark.o
	cc -std=c99 -Wall -Wextra -Ivendor -c vendor/transfer.c -o build/host-transfer.o
	g++ -std=c++11 -Wall -Wextra -Werror -Ivendor -Isrc test/test.cpp build/host-spark.o build/host-transfer.o -o build/check
	./build/check

clean:
	rm -rf build
