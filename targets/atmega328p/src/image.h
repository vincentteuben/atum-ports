#pragma once

#include <stdint.h>
#include "Bootloader.h"

namespace Image
{
    constexpr uint16_t PAGE_SIZE = 128;
    constexpr uint8_t HEADER_SIZE = 20;
    constexpr uint8_t MACHINE = 6;  // Provisional AVR port-local identifier.

    inline uint32_t le(const uint8_t* bytes, uint8_t count)
    {
        uint32_t value = 0;
        for (uint8_t i = 0; i < count; ++i)
            value |= (uint32_t)bytes[i] << (8 * i);
        return value;
    }

    inline uint32_t crc32(const uint8_t* bytes, uint16_t size)
    {
        uint32_t crc = 0xffffffffUL;
        for (uint16_t i = 0; i < size; ++i)
        {
            crc ^= bytes[i];
            for (uint8_t bit = 0; bit < 8; ++bit)
                crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320UL : 0);
        }
        return ~crc;
    }

    // Validate before touching executable flash; fill unused page bytes with FF.
    inline bool load(Bootloader& device, uint32_t address, uint8_t* page)
    {
        if (!page || address > device.capacity() ||
            device.capacity() - address < HEADER_SIZE)
            return false;

        uint8_t header[HEADER_SIZE];
        for (uint8_t i = 0; i < HEADER_SIZE; ++i)
            if (!device.read(address + i, &header[i])) return false;

        if (header[0] != 'B' || header[1] != 'O' ||
            header[2] != 'O' || header[3] != 'T' ||
            le(header + 4, 2) != 1 || le(header + 6, 2) != MACHINE ||
            le(header + 12, 4) != 0)
            return false;

        const uint32_t length = le(header + 8, 4);
        if (!length || length > PAGE_SIZE || (length & 1) ||
            length > device.capacity() - address - HEADER_SIZE)
            return false;

        for (uint16_t i = 0; i < PAGE_SIZE; ++i)
        {
            page[i] = 0xff;
            if (i < length && !device.read(address + HEADER_SIZE + i, &page[i]))
                return false;
        }
        return crc32(page, (uint16_t)length) == le(header + 16, 4);
    }
}
