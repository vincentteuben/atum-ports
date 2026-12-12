Byte-for-byte upstream source files from ATUM commit 4892f7fa0c927e933148eaf86b6be623a5d367bf:
include/Bootloader.h, include/atum.h, include/transfer.h, src/spark.c, src/transfer.c.
The port does not modify these sources. The transfer functions use caller-provided
sizes; the upstream 512 KiB default macro is not used on 16-bit AVR.
