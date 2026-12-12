#include "flame512.h"
#include "atum.h"
#include "transfer.h"

static const uint8_t oracle[] = {
    0x00,0x01,0x80,0x00, 0x00,0x11,0x88,0x00,
    0x00,0x09,0x90,0x00, 0x00,0x07,0xe0,0x00,
    0x00,0x02,0x40,0x00, 0x00,0x04,0x20,0x00,
    0x00,0x08,0x10,0x00, 0x00,0x10,0x08,0x00,
    0x00,0x23,0xc4,0x00, 0x00,0x4c,0x32,0x00,
    0x00,0xb1,0x8d,0x00, 0x01,0x45,0xa2,0x80,
    0x02,0x33,0xcc,0x40, 0x04,0x07,0xe0,0x20,
    0x0f,0xff,0xff,0xf0, 0x00,0x00,0x00,0x00
};

static volatile uint8_t arena[FLAME_BYTES + 2];
static uint8_t verified[FLAME_BYTES];
static int passed;

static int spark(void)
{
    static int first = 1;
    if (first)
    {
        if (*atum_memory()) return 0;
        for (size_t i = 0; i < sizeof oracle; ++i)
            if (atum_bitmap()[i]) return 0;
        first = 0;
    }

    for (unsigned round = 0; round < 3; ++round)
    {
        *atum_memory() = 0xffff;
        for (size_t i = 0; i < sizeof oracle; ++i)
            atum_bitmap()[i] = 0xa5;
        if (atum_boot() != 0x1337 || *atum_memory() != 0x1337) return 0;
        for (size_t i = 0; i < sizeof oracle; ++i)
            if (atum_bitmap()[i] != oracle[i]) return 0;
    }
    return 1;
}

static int transfer(const uint8_t* source, uint32_t hash)
{
    volatile uint8_t* ram = arena + 1;
    uint8_t chunk[ATUM_CHUNK_SIZE];
    uint32_t seed = 0x1337;

    for (size_t i = 0; i < sizeof arena; ++i) arena[i] = 0xa5;
    for (size_t offset = 0; offset < FLAME_BYTES; offset += sizeof chunk)
    {
        for (size_t i = 0; i < sizeof chunk; ++i)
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
        if (!atum_receive(ram, FLAME_BYTES, offset, chunk, sizeof chunk))
            return 0;
    }

    if (atum_checksum(ram, FLAME_BYTES) != hash) return 0;
    if (atum_receive(ram, FLAME_BYTES, FLAME_BYTES - 1, chunk, sizeof chunk) ||
        atum_receive(ram, FLAME_BYTES, FLAME_BYTES + 1, chunk, 1) ||
        atum_receive(ram, FLAME_BYTES, 0, chunk, 0) ||
        atum_receive(0, FLAME_BYTES, 0, chunk, 1) ||
        atum_receive(ram, FLAME_BYTES, 0, 0, 1)) return 0;

    /* Independent corruption and repair, with both boundary guards. */
    const uint8_t original = ram[17];
    ram[17] ^= 1;
    if (atum_checksum(ram, FLAME_BYTES) == hash ||
        !atum_receive(ram, FLAME_BYTES, 17, &original, 1) ||
        atum_checksum(ram, FLAME_BYTES) != hash ||
        arena[0] != 0xa5 || arena[FLAME_BYTES + 1] != 0xa5) return 0;

    if (source)
    {
        for (size_t i = 0; i < FLAME_BYTES; ++i)
        {
            verified[i] = ram[i];
            if (verified[i] != source[i]) return 0;
        }
    }
    return 1;
}

int flame512_run(const uint8_t* logo, size_t size)
{
    passed = 0;
    if (!logo || size != FLAME_BYTES ||
        atum_checksum(logo, size) != 0xc956eba4u || !spark()) return 0;

    passed = transfer(0, 0x18465aa7u) && transfer(logo, 0xc956eba4u);
    return passed;
}

const uint8_t* flame512_pixels(void)
{
    return passed ? verified : 0;
}

int flame512_render(void* framebuffer, size_t capacity, size_t stride)
{
    if (!framebuffer || stride < SCREEN_WIDTH * 2u ||
        stride > capacity / SCREEN_HEIGHT) return 0;

    const size_t left = (SCREEN_WIDTH - FLAME_SIDE) / 2;
    const size_t top = (SCREEN_HEIGHT - FLAME_SIDE) / 2;
    uint8_t* screen = framebuffer;

    for (size_t y = 0; y < SCREEN_HEIGHT; ++y)
    {
        uint8_t* row = screen + y * stride;
        for (size_t x = 0; x < SCREEN_WIDTH; ++x)
        {
            uint16_t color = 0xf800;
            if (passed)
            {
                color = 0x0020;
                if (x >= left && x < left + FLAME_SIDE &&
                    y >= top && y < top + FLAME_SIDE)
                {
                    const size_t i = ((y - top) * FLAME_SIDE + x - left) * 2;
                    color = verified[i] | ((uint16_t)verified[i + 1] << 8);
                }
                else if (x >= left - 3 && x < left + FLAME_SIDE + 3 &&
                         y >= top - 3 && y < top + FLAME_SIDE + 3)
                    color = 0x07e0;
            }
            row[x * 2] = (uint8_t)color;
            row[x * 2 + 1] = (uint8_t)(color >> 8);
        }
    }
    return 1;
}
