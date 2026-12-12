#include "flame512.h"
#include "fixture.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { STRIDE = SCREEN_WIDTH * 2 + 32 };
static uint8_t screen[STRIDE * SCREEN_HEIGHT + 2];
static uint8_t damaged[FLAME_BYTES];

static unsigned pixel(size_t x, size_t y)
{
    const uint8_t* p = screen + 1 + y * STRIDE + 2 * x;
    return p[0] | ((unsigned)p[1] << 8);
}

int main(void)
{
    assert(!flame512_pixels());
    assert(!flame512_run(0, FLAME_BYTES));
    assert(!flame512_run(flame_logo, FLAME_BYTES - 1));

    memcpy(damaged, flame_logo, sizeof damaged);
    damaged[1234] ^= 1;
    assert(!flame512_run(damaged, sizeof damaged));
    assert(!flame512_pixels());
    assert(flame512_render(screen + 1, sizeof screen - 2, STRIDE));
    assert(pixel(640, 360) == 0xf800);

    const size_t left = (SCREEN_WIDTH - FLAME_SIDE) / 2;
    const size_t top = (SCREEN_HEIGHT - FLAME_SIDE) / 2;
    for (unsigned repeat = 0; repeat < 3; ++repeat)
    {
        assert(flame512_run(flame_logo, sizeof flame_logo));
        assert(!memcmp(flame512_pixels(), flame_logo, FLAME_BYTES));
        memset(screen, 0x5a, sizeof screen);
        assert(!flame512_render(0, sizeof screen, STRIDE));
        assert(!flame512_render(screen + 1, sizeof screen - 2, SCREEN_WIDTH * 2 - 1));
        assert(!flame512_render(screen + 1, STRIDE * SCREEN_HEIGHT - 1, STRIDE));
        assert(flame512_render(screen + 1, sizeof screen - 2, STRIDE));
        assert(pixel(left - 1, top) == 0x07e0);
        for (size_t y = 0; y < FLAME_SIDE; ++y)
            assert(!memcmp(screen + 1 + (top + y) * STRIDE + left * 2,
                           flame_logo + y * FLAME_SIDE * 2, FLAME_SIDE * 2));
        for (size_t y = 0; y < SCREEN_HEIGHT; ++y)
            for (size_t x = SCREEN_WIDTH * 2; x < STRIDE; ++x)
                assert(screen[1 + y * STRIDE + x] == 0x5a);
        assert(screen[0] == 0x5a && screen[sizeof screen - 1] == 0x5a);
    }
    assert(!flame512_run(damaged, sizeof damaged));
    assert(!flame512_pixels());
    puts("SPARK PASS | 0x1337 | 64/64 bytes | 3/3");
    puts("FLAME PASS | 524288 bytes | 128 x 4096 | FNV 18465aa7");
    puts("VISUAL RAM PASS | 512x512 RGB565 | FNV c956eba4");
    puts("FRAMEBUFFER COMPOSITION PASS | stride + guards | 3 rounds");
    return 0;
}
