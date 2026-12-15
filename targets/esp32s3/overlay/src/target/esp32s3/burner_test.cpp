#ifdef ATUM_BURNER_ESP32S3
#include <Arduino.h>
#include "target/esp32s3/bootloader.h"
#include "atum_esp32s3_images.h"

namespace {
constexpr uint32_t image1=256, image2=512, marker_address=4095;
constexpr uint8_t marker=0xa7;
static bool completed, accepted, installed;

template<size_t N>
bool install(Bootloader& b,uint32_t address,const uint8_t (&image)[N]) {
    for (size_t i=0;i<N;++i) {
        if (!b.write(address+i,image[i])) return false;
        uint8_t byte=0;
        if (!b.read(address+i,&byte) || byte!=image[i]) return false;
        if ((i%16)==15) delay(1);
    }
    return true;
}

template<size_t N>
bool match(Bootloader& b,uint32_t address,const uint8_t (&image)[N]) {
    for (size_t i=0;i<N;++i) {
        uint8_t byte=0;
        if (!b.read(address+i,&byte) || byte!=image[i]) return false;
    }
    return true;
}

bool run(bool flame_ok) {
    if (!flame_ok) { Serial.println("BURNER prerequisite FLAME | FAIL"); return false; }
    int context=41;
    Esp32S3Bootloader adapter(&context);
    Bootloader& b=adapter;
    uint8_t byte=0x55;
    int32_t result=-99;
    Serial.printf("ATUM / BURNER | NVS capacity %u bytes\n",static_cast<unsigned>(b.capacity()));
    if (b.capacity()!=4096 || b.rx(&byte) || byte!=0x55) return false;
    for (unsigned i=0;i<256;++i) {
        if (!b.tx(i) || b.tx(i) || b.rx(nullptr) || !b.rx(&byte) || byte!=i || b.rx(&byte)) return false;
    }
    Serial.println("TX/RX | PASS | 256/256 | local loopback");
    byte=0x55;
    if (b.write(b.capacity(),0) || b.read(b.capacity(),&byte) || byte!=0x55 ||
        b.read(0,nullptr) || b.boot(0,nullptr) || b.boot(b.capacity(),&result) || result!=-99) return false;
    Serial.println("BOUNDS | PASS");
    if (!b.read(marker_address,&byte)) return false;
    if (byte==marker) {
        // No writes on the reboot path. Verify exact stored image bytes.
        if (!match(b,image1,atum_kernel_v1) || !match(b,image2,atum_kernel_v2)) return false;
        for (unsigned i=0;i<256;++i) {
            if (!b.read(i,&byte) || byte!=i) return false;
        }
        Serial.println("FLASH PERSISTENCE | PASS | no reinstall");
    } else {
        if (byte!=0xff) { Serial.println("FLASH marker invalid"); return false; }
        for (unsigned i=0;i<256;++i) {
            if (!b.write(i,i) || !b.read(i,&byte) || byte!=i) return false;
            if ((i%16)==15) delay(1);
        }
        if (!install(b,image1,atum_kernel_v1) || !install(b,image2,atum_kernel_v2)) return false;
        Serial.println("FLASH WRITE/READ | PASS");
        const unsigned offsets[]={0,4,6,8,12,16,20};
        for (unsigned offset:offsets) {
            if (!b.write(image1+offset,atum_kernel_v1[offset]^0xff)) return false;
            if (b.boot(image1,&result) || result!=-99) return false;
            if (!b.write(image1+offset,atum_kernel_v1[offset])) return false;
        }
        Serial.println("HEADER + CRC32 rejection | PASS");
    }
    Serial.println("BOOT | calling independently built Xtensa image v3 from IRAM");
    if (!b.boot(image1,&result) || result!=42) return false;
    Serial.println("EXEC MEMORY | PASS | return 42");
    Esp32S3Bootloader no_context;
    result=-99;
    if (no_context.boot(image2,&result) || result!=-99) return false;
    if (!b.boot(image2,&result) || result!=42 || context!=42) return false;
    Serial.println("CONTEXT v4 | PASS | return 42, context 42");
    if (!b.read(marker_address,&byte)) return false;
    if (byte!=marker) {
        if (!b.write(marker_address,marker)) return false;
        installed=true;
        Serial.println("BURNER INSTALL PASS | power-cycle to validate persistent boot");
    }
    return true;
}
}
void atum_esp32s3_burner_report() {
    if (!completed) return;
    if (!accepted) Serial.println("BURNER FAIL | see preceding diagnostics");
    else if (installed) Serial.println("BURNER INSTALL PASS | power-cycle required");
    else Serial.println("BURNER ACCEPTED | stored kernel returned 42 | Leave a sparkle.");
}
void atum_esp32s3_burner_run(bool flame_ok) {
    accepted=run(flame_ok);
    completed=true;
    atum_esp32s3_burner_report();
}
#endif
