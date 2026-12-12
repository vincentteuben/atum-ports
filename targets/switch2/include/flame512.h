#ifndef FLAME512_H
#define FLAME512_H

#include <stddef.h>
#include <stdint.h>

enum {
    FLAME_SIDE = 512,
    FLAME_BYTES = 512 * 512 * 2,
    SCREEN_WIDTH = 1280,
    SCREEN_HEIGHT = 720
};

/* Returns zero on failure; no verified bytes are exposed until full PASS. */
int flame512_run(const uint8_t* logo, size_t size);
const uint8_t* flame512_pixels(void);

/* Compose from verified RAM, or paint solid red on failed acceptance.
 * stride is bytes per row; capacity includes all rows and padding. */
int flame512_render(void* framebuffer, size_t capacity, size_t stride);

#endif
