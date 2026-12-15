# ATUM — generic ESP32-S3 / CrowPanel

Independent qualification of the original ATUM ESP32-S3 UART0 adapter.
Reference baseline `235cc76ee0e51faa3487a875a4f2c26d9e31c93a`; six board-specific sources are imported
unchanged and recorded in port.json. The shared core, config, design oracle,
native kernel inputs and Bootloader contract remain pinned upstream.

From this directory, install Git, Python 3 and PlatformIO Core, then:

    sh build.sh all
    sh build.sh spark
    sh build.sh flame
    sh build.sh burner

Each invocation prepares an isolated upstream checkout with the port overlay.
The build prints the actual output location and never uploads or erases flash.
Stage profiles remain identical to the upstream configuration: serial SPARK,
PSRAM FLAME and NVS BURNER with its original native image ABI. The original
Cardputer ADV port remains separate.

See the [pinned upstream hardware instructions](https://github.com/vincentteuben/atum/blob/235cc76ee0e51faa3487a875a4f2c26d9e31c93a/README.md)
for exact hardware, power-cycle, serial, partition and backup requirements.
Do not infer physical acceptance from compiling. New independent CI pending;
existing upstream acceptance remains historical evidence.

This is not the TAB5 ESP32-P4 bootloader. Reference compatibility entry
points are retained until independent qualification and consumers are migrated.
