#include <avr/io.h>
#include <avr/pgmspace.h>
#include <util/delay.h>

extern "C" {
#include "atum.h"
#include "transfer.h"
}

#include "oracle.h"

#if STAGE >= 2
#include "bootloader.h"
#include "kernel_image.h"
#endif

namespace
{
    void uart_init()
    {
        UCSR0A = _BV(U2X0);
        UBRR0 = 16;   // 115200 baud at 16 MHz, double speed.
        UCSR0B = _BV(TXEN0);
        UCSR0C = _BV(UCSZ01) | _BV(UCSZ00);
    }

    void print(const char* message)
    {
        while (*message)
        {
            while (!(UCSR0A & _BV(UDRE0))) {}
            UDR0 = *message++;
        }
    }

    void report(const char* message, bool pass)
    {
        if (pass) PORTB |= _BV(PORTB5);
        for (;;)
        {
            print(message);
            print("\r\n");
            _delay_ms(3000);
        }
    }

    bool spark()
    {
        if (*atum_memory() != 0) return false;
        for (uint8_t i = 0; i < ATUM_LOGO_SIZE; ++i)
            if (atum_bitmap()[i] != 0) return false;

        for (uint8_t round = 0; round < 3; ++round)
        {
            *atum_memory() = 0xffff;
            for (uint8_t i = 0; i < ATUM_LOGO_SIZE; ++i)
                atum_bitmap()[i] = 0xa5;

            if (atum_boot() != 0x1337 || *atum_memory() != 0x1337)
                return false;
            for (uint8_t i = 0; i < ATUM_LOGO_SIZE; ++i)
                if (atum_bitmap()[i] != pgm_read_byte(oracle + i)) return false;
        }
        return true;
    }

#if STAGE >= 1
    constexpr uint16_t SIZE = 1024;
    constexpr uint8_t CHUNK = 64;
    static volatile uint8_t arena[SIZE + 2];

    uint8_t pattern(uint16_t i)
    {
        return (uint8_t)(i * 29u + (i >> 3) + 0x53u);
    }

    bool flame()
    {
        volatile uint8_t* ram = arena + 1;
        uint8_t data[CHUNK];

        for (uint8_t round = 0; round < 100; ++round)
        {
            arena[0] = 0x17;
            arena[SIZE + 1] = 0xe9;
            for (uint16_t i = 0; i < SIZE; ++i) ram[i] = 0xa5;

            for (uint16_t offset = 0; offset < SIZE; offset += CHUNK)
            {
                for (uint8_t i = 0; i < CHUNK; ++i) data[i] = pattern(offset + i);
                if (!atum_receive(ram, SIZE, offset, data, CHUNK)) return false;
            }

            if (atum_checksum(ram, SIZE) != FLAME_HASH ||
                arena[0] != 0x17 || arena[SIZE + 1] != 0xe9)
                return false;
            if (atum_receive(ram, SIZE, SIZE - 1, data, CHUNK) ||
                atum_receive(ram, SIZE, 0, data, 0) ||
                atum_receive(ram, SIZE, SIZE + 1, data, 1) ||
                atum_receive(nullptr, SIZE, 0, data, 1) ||
                atum_receive(ram, SIZE, 0, nullptr, 1))
                return false;

            ram[17] ^= 1;
            if (atum_checksum(ram, SIZE) == FLAME_HASH) return false;
            data[0] = pattern(17);
            if (!atum_receive(ram, SIZE, 17, data, 1) ||
                atum_checksum(ram, SIZE) != FLAME_HASH ||
                arena[0] != 0x17 || arena[SIZE + 1] != 0xe9)
                return false;
        }
        return true;
    }
#endif

#if STAGE >= 2
    constexpr uint16_t IMAGE_ADDRESS = 256;
    constexpr uint16_t MARKER_ADDRESS = 1023;
    constexpr uint8_t MARKER = 0x13;

    bool burner(bool& installed)
    {
        AVRBootloader device;
        uint8_t byte = 0xab;
        int32_t result = -1;

        if (device.capacity() != 1024 || device.rx(&byte) || byte != 0xab ||
            device.rx(nullptr) || device.read(1024, &byte) ||
            device.read(0, nullptr) || device.write(1024, 0) ||
            device.boot(1024, &result) || result != -1 ||
            device.boot(IMAGE_ADDRESS, nullptr))
            return false;

        if (!device.read(MARKER_ADDRESS, &byte)) return false;
        installed = byte != MARKER;

        for (uint16_t i = 0; i < 256; ++i)
        {
            byte = 0;
            if (!device.tx((uint8_t)i) || device.tx(0) ||
                device.rx(nullptr) || !device.rx(&byte) || byte != i ||
                device.rx(&byte) || byte != i)
                return false;
            if (installed && !device.write(i, (uint8_t)i)) return false;
            if (!device.read(i, &byte) || byte != i) return false;
        }

        for (uint16_t i = 0; i < sizeof(kernel_image); ++i)
        {
            uint8_t expected = pgm_read_byte(kernel_image + i);
            if (installed && !device.write(IMAGE_ADDRESS + i, expected)) return false;
            if (!device.read(IMAGE_ADDRESS + i, &byte) || byte != expected) return false;
        }

        if (installed)
        {
            const uint8_t offsets[] = {0, 4, 6, 8, 12, 16, 20};
            for (uint8_t i = 0; i < sizeof(offsets); ++i)
            {
                uint16_t address = IMAGE_ADDRESS + offsets[i];
                if (!device.read(address, &byte) ||
                    !device.write(address, byte ^ 1)) return false;
                result = -1;
                if (device.boot(IMAGE_ADDRESS, &result) || result != -1 ||
                    !device.write(address, byte)) return false;
            }
        }

        if (!device.boot(IMAGE_ADDRESS, &result) || result != 42) return false;
        return !installed || device.write(MARKER_ADDRESS, MARKER);
    }
#endif
}

int main()
{
    DDRB |= _BV(DDB5);
    uart_init();

    if (!spark()) report("SPARK FAIL", false);
    print("SPARK PASS | 0x1337 | 64/64 bytes | 3/3\r\n");

#if STAGE >= 1
    if (!flame()) report("FLAME FAIL", false);
    print("FLAME PASS | 1024 bytes | 100 rounds\r\n");
#endif

#if STAGE >= 2
    bool installed = false;
    if (!burner(installed)) report("BURNER FAIL", false);
    report(installed ? "BURNER INSTALL PASS | native AVR | 42" :
                       "BURNER ACCEPTED | cold boot | 42", true);
#elif STAGE == 1
    report("FLAME PASS | 1024 bytes | 100 rounds", true);
#else
    report("SPARK PASS | 0x1337 | 64/64 bytes | 3/3", true);
#endif
}
