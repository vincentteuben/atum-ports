#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>

extern "C" {
#include "atum.h"
#include "transfer.h"
}

#if STAGE >= 1
#include "fixture.h"
#endif
#if STAGE >= 2
#include "target/esp32s3/bootloader.h"
#include "atum_esp32s3_images.h"
#endif

namespace
{
    constexpr uint16_t WIDTH = 240;
    constexpr uint16_t HEIGHT = 135;
    Adafruit_ST7789 display(&SPI, 37, 34, 33);
    const char* status = "START";
    bool success = false;

    constexpr uint8_t oracle[] = {
        0x00,0x01,0x80,0x00, 0x00,0x11,0x88,0x00,
        0x00,0x09,0x90,0x00, 0x00,0x07,0xe0,0x00,
        0x00,0x02,0x40,0x00, 0x00,0x04,0x20,0x00,
        0x00,0x08,0x10,0x00, 0x00,0x10,0x08,0x00,
        0x00,0x23,0xc4,0x00, 0x00,0x4c,0x32,0x00,
        0x00,0xb1,0x8d,0x00, 0x01,0x45,0xa2,0x80,
        0x02,0x33,0xcc,0x40, 0x04,0x07,0xe0,0x20,
        0x0f,0xff,0xff,0xf0, 0x00,0x00,0x00,0x00
    };

    void label(const char* stage, const char* result, uint16_t color)
    {
        display.fillRect(0, 0, 55, HEIGHT, ST77XX_BLACK);
        display.setTextSize(1);
        display.setTextColor(color);
        display.setCursor(3, 5);
        display.println("ATUM");
        display.setCursor(3, 25);
        display.println(stage);
        display.setCursor(3, 40);
        display.println(result);
    }

    bool spark()
    {
        if (*atum_memory() != 0) return false;
        for (size_t i = 0; i < sizeof oracle; ++i)
            if (atum_bitmap()[i] != 0) return false;

        for (unsigned round = 0; round < 3; ++round)
        {
            *atum_memory() = 0xffff;
            for (size_t i = 0; i < sizeof oracle; ++i)
                atum_bitmap()[i] = 0xa5;
            if (atum_boot() != 0x1337 || *atum_memory() != 0x1337) return false;
            for (size_t i = 0; i < sizeof oracle; ++i)
                if (atum_bitmap()[i] != oracle[i]) return false;
        }

        for (unsigned y = 0; y < 16; ++y)
            for (unsigned x = 0; x < 32; ++x)
                if (atum_bitmap()[y * 4 + x / 8] & (0x80 >> (x % 8)))
                    display.fillRect(56 + x * 5, 25 + y * 5, 5, 5, ST77XX_WHITE);
        label("SPARK", "PASS", ST77XX_GREEN);
        Serial.println("SPARK PASS | 0x1337 | 64/64 bytes | 3/3");
        return true;
    }

#if STAGE >= 1
    constexpr size_t SIZE = 64 * 1024;
    constexpr size_t CHUNK = 4096;
    static_assert(sizeof flame_logo == WIDTH * HEIGHT * 2, "Native LCD fixture");

    bool transfer(uint8_t* arena, uint8_t* chunk, const uint8_t* source,
                  size_t size, uint32_t hash)
    {
        // Four-byte leading guard preserves uint16_t alignment for the LCD.
        volatile uint8_t* ram = arena + 4;
        for (size_t i = 0; i < size + 8; ++i) arena[i] = 0xa5;
        uint32_t seed = 0x1337;

        for (size_t offset = 0; offset < size; offset += CHUNK)
        {
            const size_t count = size - offset < CHUNK ? size - offset : CHUNK;
            for (size_t i = 0; i < count; ++i)
            {
                if (source) chunk[i] = source[offset + i];
                else
                {
                    seed ^= seed << 13;
                    seed ^= seed >> 17;
                    seed ^= seed << 5;
                    chunk[i] = (uint8_t)seed;
                }
            }
            if (!atum_receive(ram, size, offset, chunk, count)) return false;
        }

        if (atum_checksum(ram, size) != hash ||
            atum_receive(ram, size, size - 1, chunk, 2) ||
            atum_receive(ram, size, size + 1, chunk, 1) ||
            atum_receive(ram, size, 0, chunk, 0) ||
            atum_receive(nullptr, size, 0, chunk, 1) ||
            atum_receive(ram, size, 0, nullptr, 1)) return false;

        const uint8_t original = ram[17];
        ram[17] ^= 1;
        if (atum_checksum(ram, size) == hash ||
            !atum_receive(ram, size, 17, &original, 1) ||
            atum_checksum(ram, size) != hash) return false;

        for (size_t i = 0; i < 4; ++i)
            if (arena[i] != 0xa5 || arena[size + 4 + i] != 0xa5) return false;
        if (source)
            for (size_t i = 0; i < size; ++i)
                if (ram[i] != source[i]) return false;
        return true;
    }

    bool flame()
    {
        constexpr uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
        auto* arena = static_cast<uint8_t*>(heap_caps_malloc(SIZE + 8, caps));
        auto* chunk = static_cast<uint8_t*>(heap_caps_malloc(CHUNK, caps));
        bool ok = arena && chunk && !psramFound();
        const int64_t start = esp_timer_get_time();

        for (unsigned round = 0; ok && round < 100; ++round)
        {
            ok = transfer(arena, chunk, nullptr, SIZE, STREAM_HASH);
            delay(1);
        }
        if (ok)
        {
            Serial.printf("FLAME PASS | 65536 bytes | 100 rounds | FNV %08lx | %lld ms elapsed\n",
                          (unsigned long)STREAM_HASH, (long long)((esp_timer_get_time() - start) / 1000));
            ok = transfer(arena, chunk, flame_logo, sizeof flame_logo, VISUAL_HASH);
        }
        if (ok)
        {
            // The verified framebuffer is aligned little-endian RGB565.
            display.drawRGBBitmap(0, 0, reinterpret_cast<uint16_t*>(arena + 4), WIDTH, HEIGHT);
            label("FLAME", "PASS", ST77XX_GREEN);
            Serial.printf("VISUAL RAM PASS | 240x135 RGB565 | FNV %08lx\n",
                          (unsigned long)VISUAL_HASH);
        }
        if (chunk) heap_caps_free(chunk);
        if (arena) heap_caps_free(arena);
        return ok;
    }
#endif

#if STAGE >= 2
    constexpr uint32_t IMAGE1 = 256;
    constexpr uint32_t IMAGE2 = 512;
    constexpr uint32_t MARKER_ADDRESS = 4095;
    constexpr uint8_t MARKER = 0xa7;

    template<size_t N>
    bool image(Bootloader& b, uint32_t address, const uint8_t (&bytes)[N], bool install)
    {
        for (size_t i = 0; i < N; ++i)
        {
            uint8_t value = 0;
            if (install && !b.write(address + i, bytes[i])) return false;
            if (!b.read(address + i, &value) || value != bytes[i]) return false;
            if (install && i % 16 == 15) delay(1);
        }
        return true;
    }

    bool reject(Bootloader& b, uint32_t address)
    {
        // Change high entry-offset byte, not a potentially valid offset.
        const unsigned offsets[] = {0, 4, 6, 8, 15, 16, 20};
        for (unsigned offset : offsets)
        {
            uint8_t original = 0;
            if (!b.read(address + offset, &original) ||
                !b.write(address + offset, original ^ 1)) return false;
            int32_t result = -99;
            const bool rejected = !b.boot(address, &result) && result == -99;
            const bool restored = b.write(address + offset, original);
            if (!rejected || !restored) return false;
        }
        return true;
    }

    bool burner(bool& installed)
    {
        int32_t context = 41;
        Esp32S3Bootloader adapter(&context);
        Bootloader& b = adapter;
        uint8_t value = 0x55;
        int32_t result = -99;

        if (b.capacity() != 4096 || b.rx(&value) || value != 0x55 ||
            b.rx(nullptr) || b.write(b.capacity(), 0) ||
            b.read(b.capacity(), &value) || value != 0x55 ||
            b.read(0, nullptr) || b.boot(0, nullptr) ||
            b.boot(b.capacity(), &result) || result != -99) return false;

        if (!b.read(MARKER_ADDRESS, &value)) return false;
        installed = value == 0xff;
        if (!installed && value != MARKER) return false;

        for (unsigned i = 0; i < 256; ++i)
        {
            if (!b.tx(i) || b.tx(0) || b.rx(nullptr) ||
                !b.rx(&value) || value != i || b.rx(&value) || value != i)
                return false;
            if (installed && !b.write(i, i)) return false;
            if (!b.read(i, &value) || value != i) return false;
            if (installed && i % 16 == 15) delay(1);
        }
        if (!image(b, IMAGE1, atum_kernel_v1, installed) ||
            !image(b, IMAGE2, atum_kernel_v2, installed)) return false;
        if (installed && (!reject(b, IMAGE1) || !reject(b, IMAGE2))) return false;

        Esp32S3Bootloader no_context;
        result = -99;
        if (no_context.boot(IMAGE2, &result) || result != -99) return false;
        if (!b.boot(IMAGE1, &result) || result != 42) return false;
        if (!b.boot(IMAGE2, &result) || result != 42 || context != 42) return false;

        return !installed || b.write(MARKER_ADDRESS, MARKER);
    }
#endif

    void finish(const char* stage, const char* message, bool ok)
    {
        status = message;
        success = ok;
        if (!ok) display.fillScreen(ST77XX_RED);
        label(stage, ok ? "PASS" : "FAIL", ok ? ST77XX_GREEN : ST77XX_RED);
        if (ok)
        {
            display.setCursor(188, 5);
            display.setTextColor(ST77XX_GREEN);
            display.print("PASS");
        }
        Serial.println(status);
    }
}

void setup()
{
    Serial.begin(115200);
    pinMode(38, OUTPUT);
    digitalWrite(38, LOW);
    SPI.begin(36, -1, 35, 37);
    display.init(135, 240);
    display.setRotation(1);
    display.fillScreen(ST77XX_BLACK);
    digitalWrite(38, HIGH);

    if (display.width() != WIDTH || display.height() != HEIGHT)
    {
        finish("LCD", "DISPLAY FAIL | geometry", false);
        return;
    }
    if (!spark()) { finish("SPARK", "SPARK FAIL", false); return; }

#if STAGE >= 1
    if (!flame()) { finish("FLAME", "FLAME FAIL | RAM/fixture", false); return; }
#endif
#if STAGE >= 2
    bool installed = false;
    if (!burner(installed)) { finish("BURNER", "BURNER FAIL", false); return; }
    finish("BURNER", installed ? "BURNER INSTALL PASS | native | 42 | context 42"
                                : "BURNER ACCEPTED | stored kernel | 42 | context 42", true);
    display.setCursor(3, 57);
    display.print(installed ? "INSTALL" : "STORED");
    display.setCursor(3, 72);
    display.print("42");
#elif STAGE == 1
    finish("FLAME", "FLAME PASS | 65536 bytes | 100 rounds | VISUAL RAM PASS", true);
#else
    finish("SPARK", "SPARK PASS | 0x1337 | 64/64 bytes | 3/3", true);
#endif
}

void loop()
{
    // Repeat the final result for a serial monitor connected after boot.
    Serial.println(status);
    if (success) Serial.println("Leave a sparkle.");
    delay(3000);
}
