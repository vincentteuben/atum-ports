#include "transfer.h"

int atum_receive(volatile uint8_t *ram, size_t capacity, size_t offset,
                 const uint8_t *data, size_t count)
{
    if (!ram || !data || !count || offset > capacity || count > capacity - offset)
        return 0;
    for (size_t i = 0; i < count; ++i)
        ram[offset + i] = data[i];
    for (size_t i = 0; i < count; ++i)
        if (ram[offset + i] != data[i]) return 0;
    return 1;
}

/* FNV-1a: accidental corruption check, not authentication. */
uint32_t atum_checksum(const volatile uint8_t *data, size_t count)
{
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < count; ++i)
        hash = (hash ^ data[i]) * 16777619u;
    return hash;
}
