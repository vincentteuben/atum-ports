#pragma once
#include "vendor/include/Bootloader.h"

class IPadBootloader final : public Bootloader
{
public:
    IPadBootloader(const char* path, int32_t* context, bool install);
    ~IPadBootloader() override;
    IPadBootloader(const IPadBootloader&) = delete;
    IPadBootloader& operator=(const IPadBootloader&) = delete;

    bool tx(uint8_t byte) override;
    bool rx(uint8_t* byte) override;
    uint32_t capacity() const override;
    bool write(uint32_t address, uint8_t byte) override;
    bool read(uint32_t address, uint8_t* byte) override;
    bool boot(uint32_t address, int32_t* result) override;

private:
    int32_t* context_;
    int fd_ = -1;
    bool writable_;
    bool full_ = false;
    uint8_t byte_ = 0;
};
