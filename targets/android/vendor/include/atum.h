#ifndef ATUM_H
#define ATUM_H
#include <stdint.h>
#define ATUM_LOGO_SIZE 64
#define ATUM_MAGIC 0x1337u
uint16_t atum_boot(void);
volatile uint16_t *atum_memory(void);
volatile uint8_t *atum_bitmap(void);
#endif
