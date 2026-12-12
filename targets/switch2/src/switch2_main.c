#include <switch.h>
#include "flame512.h"
#include "fixture.h"

#ifndef __SWITCH2__
#error This port requires the Switch 2 libounce toolchain.
#endif

int main(void)
{
    const int passed = flame512_run(flame_logo, sizeof flame_logo);
    Framebuffer fb = {0};

    if (R_FAILED(framebufferCreate(&fb, nwindowGetDefault(),
                                  SCREEN_WIDTH, SCREEN_HEIGHT,
                                  PIXEL_FORMAT_RGB_565, 2)))
        return 2;

    if (R_FAILED(framebufferMakeLinear(&fb)))
    {
        framebufferClose(&fb);
        return 3;
    }

    PadState pad;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);

    /* Each frame is static: no animation, no graphics engine dependency. */
    int result = passed ? 0 : 1;
    while (appletMainLoop())
    {
        padUpdate(&pad);
        if (padGetButtonsDown(&pad) & HidNpadButton_Plus) break;

        u32 stride = 0;
        void* screen = framebufferBegin(&fb, &stride);
        if (!screen)
        {
            result = 4;
            break;
        }
        const int rendered = flame512_render(screen,
                          (size_t)stride * SCREEN_HEIGHT, stride);
        framebufferEnd(&fb);
        if (!rendered)
        {
            result = 5;
            break;
        }
    }
    framebufferClose(&fb);
    return result;
}
