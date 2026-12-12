Sources are copied from ATUM 4892f7fa0c927e933148eaf86b6be623a5d367bf, with original paths retained for PlatformIO.
src/target/esp32s3/bootloader.cpp is adapted only to use namespace atum_cardadv
and MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT for staging (no PSRAM on this board).
Bootloader.h, the core C files, kernels and kernel build script are unchanged.
The fixture generator is the original ATUM tool.
