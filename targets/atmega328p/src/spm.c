#include <avr/boot.h>
#include <avr/interrupt.h>
#include <avr/eeprom.h>

#define KERNEL_ADDRESS 0x7000u

/* Stock Uno BOOTRST points to 0x7e00. ISP firmware replaces Optiboot. */
__asm__(".section .bootreset,\"ax\",@progbits\n"
        ".global boot_reset\n"
        "boot_reset: jmp 0\n"
        ".previous\n");

/* SPM may execute only from the boot section. No arbitrary flash address
 * is accepted: this helper can write exactly one reserved application page. */
void __attribute__((section(".bootloader"), noinline, used))
program_kernel_page(const uint8_t* bytes)
{
    eeprom_busy_wait();
    uint8_t saved = SREG;
    cli();

    boot_page_erase(KERNEL_ADDRESS);
    boot_spm_busy_wait();

    for (uint16_t i = 0; i < SPM_PAGESIZE; i += 2)
    {
        uint16_t word = bytes[i] | ((uint16_t)bytes[i + 1] << 8);
        boot_page_fill(KERNEL_ADDRESS + i, word);
    }

    boot_page_write(KERNEL_ADDRESS);
    boot_spm_busy_wait();
    boot_rww_enable();
    SREG = saved;
}
