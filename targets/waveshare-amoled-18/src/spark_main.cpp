#ifdef ATUM_SPARK_ESP32S3
#include <Arduino.h>
#include "waveshare_amoled_18.h"
static waveshare18::Board panel;
extern "C" {
#include "atum.h"
}

/* Independent oracle: decoded design/spark_logo_32x16_1BPP.PNG. */
static constexpr uint8_t expected[] = {
    0x00,0x01,0x80,0x00, 0x00,0x11,0x88,0x00,
    0x00,0x09,0x90,0x00, 0x00,0x07,0xe0,0x00,
    0x00,0x02,0x40,0x00, 0x00,0x04,0x20,0x00,
    0x00,0x08,0x10,0x00, 0x00,0x10,0x08,0x00,
    0x00,0x23,0xc4,0x00, 0x00,0x4c,0x32,0x00,
    0x00,0xb1,0x8d,0x00, 0x01,0x45,0xa2,0x80,
    0x02,0x33,0xcc,0x40, 0x04,0x07,0xe0,0x20,
    0x0f,0xff,0xff,0xf0, 0x00,0x00,0x00,0x00
};
static_assert(sizeof(expected) == ATUM_LOGO_SIZE, "SPARK oracle size");
static bool passed;
#ifdef ATUM_BURNER_ESP32S3
bool atum_esp32s3_flame_accepted();
void atum_esp32s3_burner_run(bool flame_ok);
void atum_esp32s3_burner_report();
#endif
#ifdef ATUM_FLAME_ESP32S3
void atum_esp32s3_flame_run(bool spark_ok);
void atum_esp32s3_flame_report();
#endif

static bool verify_spark()
{
    if (*atum_memory() != 0) return false;
    for (unsigned i = 0; i < sizeof(expected); ++i)
        if (atum_bitmap()[i] != 0) return false;
    for (unsigned pass = 0; pass < 3; ++pass) {
        *atum_memory() = static_cast<uint16_t>(0xdead + pass);
        for (unsigned i = 0; i < sizeof(expected); ++i)
            atum_bitmap()[i] = static_cast<uint8_t>(~expected[i]);
        if (atum_boot() != 0x1337u || *atum_memory() != 0x1337u)
            return false;
        for (unsigned i = 0; i < sizeof(expected); ++i)
            if (atum_bitmap()[i] != expected[i]) return false;
    }
    return true;
}

static void report()
{
    Serial.println("ATUM / SPARK | Waveshare AMOLED 1.8 V1 candidate");
    if (!passed) {
        Serial.println("SPARK FAIL | CPU + RAM verification");
        return;
    }
    for (unsigned y = 0; y < 16; ++y) {
        for (unsigned x = 0; x < 32; ++x)
            Serial.print((atum_bitmap()[y * 4 + x / 8] & (0x80u >> (x % 8))) ? '#' : ' ');
        Serial.println();
    }
    Serial.println("SPARK PASS | 0x1337 | 64/64 bytes | 3/3 boots");
    Serial.println("Leave a sparkle.");
}

void setup()
{
    Serial.begin(115200);
    passed = verify_spark();
    report();
    if(passed && panel.begin()) {
        const bool ok=panel.draw([](unsigned x,unsigned y){
            if(x<56||x>=312||y<160||y>=288)return uint16_t(0);
            const unsigned px=(x-56)/8,py=(y-160)/8;
            return uint16_t((atum_bitmap()[py*4+px/8]&(0x80u>>(px%8)))?0xffff:0);
        });
        Serial.println(ok?"AMOLED SPARK scanout submitted | inspect original crown":"AMOLED scanout FAIL");
    } else Serial.println("AMOLED initialization FAIL");
#ifdef ATUM_FLAME_ESP32S3
    atum_esp32s3_flame_run(passed);
#endif
#ifdef ATUM_BURNER_ESP32S3
    atum_esp32s3_burner_run(atum_esp32s3_flame_accepted());
#endif
}

void loop()
{
    // Repeat the report, not the test, so late-opening monitors see the result.
    delay(3000);
    report();
#ifdef ATUM_FLAME_ESP32S3
    atum_esp32s3_flame_report();
#endif
#ifdef ATUM_BURNER_ESP32S3
    atum_esp32s3_burner_report();
#endif
}
#endif
