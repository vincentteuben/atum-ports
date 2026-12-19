#pragma once
#include <stdint.h>

namespace waveshare18 {
// FT3168 requires a STOP between the register address and the read.
// Do not consume a partial read or leave a repeated-start pending.
template<class Bus>
bool read_register(Bus& bus, uint8_t address, uint8_t reg, uint8_t* data, uint8_t count) {
    if (!data || !count) return false;
    bus.beginTransmission(address);
    const bool written = bus.write(reg) == 1;
    if (bus.endTransmission(true) != 0 || !written) return false;
    if (bus.requestFrom(address, count) != count) return false;
    for (uint8_t i = 0; i < count; ++i) data[i] = uint8_t(bus.read());
    return true;
}

// The IRQ is latched by the board ISR, so a short pulse cannot be lost
// between slow display frames. Read through contact/release, not at idle.
class TouchGate {
    bool contact_ = false;
public:
    bool should_read(bool irq, bool low) const { return irq || low || contact_; }
    void finish(bool contact) { contact_ = contact; }
};
}
