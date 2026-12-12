#pragma once
#include "Bootloader.h"

class PosixBootloader final : public Bootloader
{
public:
    explicit PosixBootloader(const char* path, void* context = nullptr);
    ~PosixBootloader() override;
    PosixBootloader(const PosixBootloader&) = delete;
    PosixBootloader& operator=(const PosixBootloader&) = delete;

    bool tx(uint8_t byte) override;
    bool rx(uint8_t* byte) override;
    uint32_t capacity() const override;
    bool write(uint32_t address, uint8_t byte) override;
    bool read(uint32_t address, uint8_t* byte) override;
    bool boot(uint32_t address, int32_t* result) override;

private:
    void* context_;
    int fd_ = -1;
    uint8_t byte_ = 0;
    bool full_ = false;
};
