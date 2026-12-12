#include "bootloader.h"
#include "image.h"

#include <avr/eeprom.h>
#include <avr/pgmspace.h>
#include <avr/io.h>

extern "C" void program_kernel_page(const uint8_t* bytes);

namespace
{
    constexpr uint16_t KERNEL_ADDRESS = 0x7000;
    static_assert(SPM_PAGESIZE == Image::PAGE_SIZE, "Unexpected AVR flash page");

    bool matches(const uint8_t* page)
    {
        for (uint16_t i = 0; i < Image::PAGE_SIZE; ++i)
            if (pgm_read_byte(KERNEL_ADDRESS + i) != page[i]) return false;
        return true;
    }
}

bool AVRBootloader::tx(uint8_t byte)
{
    if (full) return false;
    pending = byte;
    full = true;
    return true;
}

bool AVRBootloader::rx(uint8_t* byte)
{
    if (!byte || !full) return false;
    *byte = pending;
    full = false;
    return true;
}

uint32_t AVRBootloader::capacity() const
{
    return (uint32_t)E2END + 1;
}

bool AVRBootloader::write(uint32_t address, uint8_t byte)
{
    if (address >= capacity()) return false;
    auto ptr = reinterpret_cast<uint8_t*>((uint16_t)address);
    eeprom_update_byte(ptr, byte);
    eeprom_busy_wait();
    return eeprom_read_byte(ptr) == byte;
}

bool AVRBootloader::read(uint32_t address, uint8_t* byte)
{
    if (!byte || address >= capacity()) return false;
    *byte = eeprom_read_byte(reinterpret_cast<const uint8_t*>((uint16_t)address));
    return true;
}

bool AVRBootloader::boot(uint32_t address, int32_t* result)
{
    if (!result) return false;

    uint8_t page[Image::PAGE_SIZE];
    if (!Image::load(*this, address, page)) return false;

    // Avoid unnecessary flash wear on subsequent boots.
    if (!matches(page)) program_kernel_page(page);
    if (!matches(page)) return false;

    // AVR function pointers contain word addresses; the linker uses bytes.
    using Entry = int32_t (*)();
    const auto entry = reinterpret_cast<Entry>(KERNEL_ADDRESS / 2);
    *result = entry();
    return true;
}

// The AVR C++ runtime has no heap here. Virtual deleting destructors still
// require these symbols; no objects are allocated dynamically.
void operator delete(void*) noexcept {}
void operator delete(void*, unsigned int) noexcept {}
