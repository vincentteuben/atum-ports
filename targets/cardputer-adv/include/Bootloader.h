#pragma once

#include <stdint.h>

class Bootloader
{
public:
    virtual ~Bootloader() = default;

    // Nonblocking byte communication. False means no byte was transferred.
    // On failed reception, the output byte remains unchanged.
    virtual bool tx(uint8_t byte) = 0;
    virtual bool rx(uint8_t* byte) = 0;

    // Persistent byte-addressable memory. Addresses are in [0, capacity()).
    // Successful writes survive a restart; no separate flush is required.
    // Invalid addresses and null output pointers fail.
    virtual uint32_t capacity() const = 0;
    virtual bool write(uint32_t address, uint8_t byte) = 0;
    virtual bool read(uint32_t address, uint8_t* byte) = 0;

    // Validate the image header and payload CRC32, load and execute a kernel
    // stored at address. The caller selects the image; no automatic policy.
    // True means the kernel was called and returned; result is its return code.
    // False means boot failed; result remains unchanged. Null result fails.
    // Payloads are target-specific. CRC32 is not an authenticity check.
    virtual bool boot(uint32_t address, int32_t* result) = 0;
};
