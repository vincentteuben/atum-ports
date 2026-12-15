#pragma once
#include "Bootloader.h"
#include <nvs.h>

class Esp32S3Bootloader final : public Bootloader {
public:
    explicit Esp32S3Bootloader(void* context = nullptr);
    ~Esp32S3Bootloader() override;
    Esp32S3Bootloader(const Esp32S3Bootloader&) = delete;
    Esp32S3Bootloader& operator=(const Esp32S3Bootloader&) = delete;
    bool tx(uint8_t byte) override;
    bool rx(uint8_t* byte) override;
    uint32_t capacity() const override;
    bool write(uint32_t address, uint8_t byte) override;
    bool read(uint32_t address, uint8_t* byte) override;
    bool boot(uint32_t address, int32_t* result) override;
private:
    bool load_page(uint32_t address, uint8_t* page) const;
    bool load(uint32_t address, uint8_t* data, uint32_t count) const;
    nvs_handle_t handle_ = 0;
    bool opened_ = false;
    bool full_ = false;
    uint8_t byte_ = 0;
    void* context_;
};
