#include <stdint.h>

/* AVR int is 16 bits. BOOT v1 requires an explicit 32-bit return ABI. */
int32_t kernel(void)
{
    return 42;
}
