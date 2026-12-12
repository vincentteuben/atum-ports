#include "acceptance.h"
#include "bootloader.h"
#include "hello_image.h"
#include "context_image.h"

#include <algorithm>
#include <vector>

extern "C" {
#include "atum.h"
#include "transfer.h"
}

namespace
{
    // Independent upstream bitmap binary oracle, blob c467c612ec5245c60b41f6c8f5e4f315a84dfbb7.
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

    constexpr size_t SIZE = 512u * 1024u;
    constexpr size_t CHUNK = 4096;
    constexpr uint32_t STREAM_HASH = 0x18465aa7u;
    constexpr uint32_t LOGO_HASH = 0xc956eba4u;

    bool transfer(const uint8_t* logo, uint32_t hash, uint8_t* verified)
    {
        std::vector<uint8_t> arena(SIZE + 2, 0xa5);
        volatile uint8_t* ram = arena.data() + 1;
        uint8_t chunk[CHUNK];
        uint32_t seed = 0x1337;

        for (size_t offset = 0; offset < SIZE; offset += CHUNK)
        {
            for (size_t i = 0; i < CHUNK; ++i)
            {
                if (logo) chunk[i] = logo[offset + i];
                else
                {
                    seed ^= seed << 13;
                    seed ^= seed >> 17;
                    seed ^= seed << 5;
                    chunk[i] = (uint8_t)seed;
                }
            }
            if (!atum_receive(ram, SIZE, offset, chunk, CHUNK)) return false;
        }

        if (atum_checksum(ram, SIZE) != hash) return false;
        if (atum_receive(ram, SIZE, SIZE - 1, chunk, CHUNK) ||
            atum_receive(ram, SIZE, SIZE + 1, chunk, 1) ||
            atum_receive(ram, SIZE, 0, chunk, 0) ||
            atum_receive(nullptr, SIZE, 0, chunk, 1) ||
            atum_receive(ram, SIZE, 0, nullptr, 1))
            return false;

        const uint8_t original = ram[17];
        ram[17] ^= 1;
        if (atum_checksum(ram, SIZE) == hash ||
            !atum_receive(ram, SIZE, 17, &original, 1) ||
            atum_checksum(ram, SIZE) != hash ||
            arena.front() != 0xa5 || arena.back() != 0xa5)
            return false;

        if (verified)
            for (size_t i = 0; i < SIZE; ++i) verified[i] = ram[i];
        return true;
    }

    constexpr uint32_t HELLO = 256;
    constexpr uint32_t CONTEXT = 8192;
    constexpr uint32_t MARKER = 0;
    constexpr uint32_t VALUES = 16384;
    constexpr uint8_t INSTALLED = 0x13;
    static_assert(sizeof(hello_image) <= CONTEXT - HELLO, "Image overlap");
    static_assert(sizeof(context_image) <= VALUES - CONTEXT, "Image overlap");

    bool image(Bootloader& device, uint32_t address, const uint8_t* bytes,
               size_t size, bool install)
    {
        for (size_t i = 0; i < size; ++i)
        {
            uint8_t value = 0;
            if (install && !device.write(address + i, bytes[i])) return false;
            if (!device.read(address + i, &value) || value != bytes[i]) return false;
        }
        return true;
    }

    bool reject(Bootloader& device, uint32_t address)
    {
        // Alter one byte at a time; always attempt restoration before returning.
        // Corrupt the high entry-offset byte: always outside the payload.
        // On x86-64 an entry offset of one is legal, not a rejection test.
        const uint8_t offsets[] = {0, 4, 6, 8, 15, 16, 20};
        for (uint8_t offset : offsets)
        {
            uint8_t original = 0;
            if (!device.read(address + offset, &original) ||
                !device.write(address + offset, original ^ 1)) return false;
            int32_t result = -1;
            const bool rejected = !device.boot(address, &result) && result == -1;
            const bool restored = device.write(address + offset, original);
            if (!rejected || !restored) return false;
        }
        return true;
    }
}

bool spark(uint8_t* bitmap)
{
    if (!bitmap) return false;
    static bool first = true;
    if (first)
    {
        if (*atum_memory() != 0) return false;
        for (size_t i = 0; i < sizeof(oracle); ++i)
            if (atum_bitmap()[i] != 0) return false;
        first = false;
    }

    for (unsigned round = 0; round < 3; ++round)
    {
        *atum_memory() = 0xffff;
        for (size_t i = 0; i < sizeof(oracle); ++i) atum_bitmap()[i] = 0xa5;
        if (atum_boot() != 0x1337 || *atum_memory() != 0x1337) return false;
        for (size_t i = 0; i < sizeof(oracle); ++i)
        {
            bitmap[i] = atum_bitmap()[i];
            if (bitmap[i] != oracle[i]) return false;
        }
    }
    return true;
}

bool flame(const uint8_t* logo, size_t size, uint8_t* verified)
{
    if (!logo || !verified || size != SIZE ||
        atum_checksum(logo, size) != LOGO_HASH) return false;
    return transfer(nullptr, STREAM_HASH, nullptr) &&
           transfer(logo, LOGO_HASH, verified);
}

const char* burner(const char* path, bool install)
{
    int32_t context = 41;
    IPadBootloader device(path, &context, install);
    if (device.capacity() != 1024u * 1024u) return "BURNER FAIL | storage";
    uint8_t byte = 0xab;
    int32_t result = -1;

    if (device.rx(&byte) || byte != 0xab ||
        device.rx(nullptr) || device.read(device.capacity(), &byte) ||
        device.read(0, nullptr) || device.write(device.capacity(), 0) ||
        device.boot(device.capacity(), &result) || result != -1 ||
        device.boot(HELLO, nullptr))
        return "BURNER FAIL | bounds";

    if (install)
    {
        if (!device.write(MARKER, 0)) return "BURNER FAIL | marker clear";
    }
    else if (!device.read(MARKER, &byte) || byte != INSTALLED)
        return "BURNER FAIL | no installed image";

    for (uint32_t i = 0; i < 256; ++i)
    {
        if (!device.tx((uint8_t)i) || device.tx(0) ||
            device.rx(nullptr) || !device.rx(&byte) || byte != i ||
            device.rx(&byte) || byte != i)
            return "BURNER FAIL | loopback";
        if (install && !device.write(VALUES + i, (uint8_t)i))
            return "BURNER FAIL | persistent write";
        if (!device.read(VALUES + i, &byte) || byte != i)
            return "BURNER FAIL | persistent readback";
    }

    if (!image(device, HELLO, hello_image, sizeof(hello_image), install) ||
        !image(device, CONTEXT, context_image, sizeof(context_image), install))
        return "BURNER FAIL | image storage";

    if (install && (!reject(device, HELLO) || !reject(device, CONTEXT)))
        return "BURNER FAIL | invalid image accepted";

    // V2 without opaque context must fail closed.
    IPadBootloader no_context(path, nullptr, false);
    result = -1;
    if (no_context.boot(CONTEXT, &result) || result != -1)
        return "BURNER FAIL | missing context";

    if (!device.boot(HELLO, &result) || result != 42)
        return "BURNER FAIL | interpreted v1";
    if (!device.boot(CONTEXT, &result) || result != 42 || context != 42)
        return "BURNER FAIL | interpreted v2 context";

    if (install && !device.write(MARKER, INSTALLED))
        return "BURNER FAIL | durable marker";
    return install ? "BURNER INSTALL PASS | ARM64-INTERPRETED | 42 | context 42"
                   : "BURNER STORED PASS | ARM64-INTERPRETED | 42 | context 42";
}
