#pragma once

#include "Bootloader.h"

class AVRBootloader final : public Bootloader
{
public:
    bool tx(uint8_t byte) override;
    bool rx(uint8_t* byte) override;

    uint32_t capacity() const override;
    bool write(uint32_t address, uint8_t byte) override;
    bool read(uint32_t address, uint8_t* byte) override;

    bool boot(uint32_t address, int32_t* result) override;

private:
    uint8_t pending = 0;
    bool full = false;
};
