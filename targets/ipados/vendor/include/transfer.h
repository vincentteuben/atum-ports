#ifndef ATUM_TRANSFER_H
#define ATUM_TRANSFER_H
#include <stddef.h>
#include <stdint.h>
#define ATUM_TRANSFER_SIZE (512u * 1024u)
#define ATUM_CHUNK_SIZE 4096u
/* Copy a bounded chunk into caller-owned RAM, then verify its readback. */
int atum_receive(volatile uint8_t *ram, size_t capacity, size_t offset,
                 const uint8_t *data, size_t count);
uint32_t atum_checksum(const volatile uint8_t *data, size_t count);
int atum_transfer_test(void);
#endif
