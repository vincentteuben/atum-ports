#ifdef ATUM_FLAME_ESP32S3
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <string.h>
extern "C" {
#include "atum.h"
#include "flame.h"
#include "transfer.h"
}

namespace {
constexpr uint32_t caps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
constexpr uint32_t checksum = 0x18465aa7u;
constexpr unsigned rounds = 100;
static uint8_t chunk[ATUM_CHUNK_SIZE];
static uint8_t image[FLAME_2K];
static bool completed;
static bool accepted;

struct Buffer {
    uint8_t *p;
    explicit Buffer(size_t size): p(static_cast<uint8_t *>(heap_caps_malloc(size, caps))) {}
    ~Buffer() { heap_caps_free(p); }
    Buffer(const Buffer &) = delete;
    Buffer &operator=(const Buffer &) = delete;
    // MALLOC_CAP_SPIRAM is mandatory, so this allocation cannot fall back to internal RAM.
    bool valid() const { return p != nullptr; }
};

bool guards(const volatile uint8_t *p, size_t n) {
    return p[0] == 0xa5 && p[n+1] == 0x5a;
}

bool small_bitmap(size_t size) {
    Buffer b(size+2);
    if (!b.valid() || !flame_logo(image, size)) return false;
    volatile uint8_t *ram = b.p + 1;
    // Independently check expansion of the verified SPARK RAM bitmap.
    for (size_t i=0; i<size; ++i) {
        const size_t row=i/16, col=i%16, top=size==FLAME_2K ? 32 : 0;
        uint8_t expected=0;
        if (row>=top && row<top+64) {
            const uint8_t src=atum_bitmap()[(row-top)/4*4+col/4];
            const unsigned shift=6-2*(col%4);
            expected=static_cast<uint8_t>(((src>>shift)&2 ? 0xf0 : 0) |
                                           ((src>>shift)&1 ? 0x0f : 0));
        }
        if (image[i]!=expected) return false;
        ram[i]=static_cast<uint8_t>(~image[i]);
    }
    b.p[0]=0xa5; b.p[size+1]=0x5a;
    if (flame_verify(ram,image,size)) return false;
    flame_write(ram,image,size);
    if (!flame_verify(ram,image,size) || !guards(b.p,size)) return false;
    ram[size-1]^=1;
    if (flame_verify(ram,image,size)) return false;
    flame_write(ram,image,size);
    return flame_verify(ram,image,size) && guards(b.p,size);
}

void rate(const char *label, size_t bytes, int64_t us) {
    if (us>0) Serial.printf("%s | %.2f MB/s | %.3f ms\n",label,
                           static_cast<double>(bytes)/us,us/1000.0);
    else Serial.printf("%s | below timer resolution\n",label);
}

bool transfer_stress() {
    constexpr size_t n=ATUM_TRANSFER_SIZE;
    Buffer b(n+2);
    if (!b.valid()) return false;
    volatile uint8_t *ram=b.p+1;
    memset(b.p,0x33,n+2);
    b.p[0]=0xa5; b.p[n+1]=0x5a;
    memset(chunk,0x77,sizeof chunk);
    const uint32_t before=atum_checksum(ram,n);
    if (atum_receive(ram,n,n,chunk,1) ||
        atum_receive(ram,n,n-1,chunk,2) ||
        atum_receive(ram,n,0,chunk,0) ||
        atum_receive(ram,n,0,nullptr,1) ||
        atum_checksum(ram,n)!=before || !guards(b.p,n)) return false;
    Serial.println("BOUNDS | PASS");
    int64_t transfer_us=0, checksum_us=0;
    for (unsigned pass=0;pass<rounds;++pass) {
        memset(b.p+1,static_cast<int>(0x55u ^ pass),n);
        uint32_t seed=0x1337u;
        int64_t t=esp_timer_get_time();
        for (size_t offset=0;offset<n;offset+=sizeof chunk) {
            for (size_t i=0;i<sizeof chunk;++i) {
                seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
                chunk[i]=static_cast<uint8_t>(seed);
            }
            if (!atum_receive(ram,n,offset,chunk,sizeof chunk)) return false;
            if ((offset / sizeof chunk) % 16 == 15) delay(1); // Included in transfer timing.
        }
        transfer_us+=esp_timer_get_time()-t;
        t=esp_timer_get_time();
        if (atum_checksum(ram,n)!=checksum || !guards(b.p,n)) return false;
        checksum_us+=esp_timer_get_time()-t;
        if (pass==0) {
            ram[n/2]^=1;
            if (atum_checksum(ram,n)==checksum) return false;
            ram[n/2]^=1;
            if (atum_checksum(ram,n)!=checksum) return false;
            Serial.println("FLAME 512K | PASS | 128/128 chunks | FNV32 18465AA7 | guards + corruption PASS");
        }
        if ((pass+1)%10==0) Serial.printf("STRESS | %u/%u\n",pass+1,rounds);
    }
    rate("TRANSFER incl. generation, verification and yield",n*rounds,transfer_us);
    rate("CHECKSUM scan",n*rounds,checksum_us);
    // Separate sequential byte access benchmark, not UART or physical LCD rate.
    int64_t t=esp_timer_get_time();
    for (size_t i=0;i<n;++i) ram[i]=static_cast<uint8_t>(i);
    rate("WRITE",n,esp_timer_get_time()-t);
    t=esp_timer_get_time();
    uint32_t sum=0;
    for (size_t i=0;i<n;++i) sum+=ram[i];
    rate("READ",n,esp_timer_get_time()-t);
    if (sum!=static_cast<uint32_t>(n/256)*32640u || !guards(b.p,n)) return false;
    t=esp_timer_get_time();
    for (size_t i=0;i<n;++i) if (ram[i]!=static_cast<uint8_t>(i)) return false;
    rate("VERIFY",n,esp_timer_get_time()-t);
    return true;
}

uint8_t pattern(size_t i) {
    uint32_t x=static_cast<uint32_t>(i);
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16;
    return static_cast<uint8_t>(x);
}

bool scale() {
    const size_t sizes[]={512u*1024u,1024u*1024u,2u*1024u*1024u,4u*1024u*1024u,6u*1024u*1024u};
    for (const size_t n:sizes) {
        Buffer b(n+2);
        if (!b.valid()) {
            Serial.printf("SCALE | %u KiB | unavailable (optional)\n",static_cast<unsigned>(n/1024));
            continue;
        }
        volatile uint8_t *ram=b.p+1;
        b.p[0]=0xa5; b.p[n+1]=0x5a;
        for (size_t i=0;i<n;++i) {
            ram[i]=pattern(i);
            if ((i&0xffffu)==0) delay(1);
        }
        for (size_t i=0;i<n;++i) {
            if (ram[i]!=pattern(i)) return false;
            if ((i&0xffffu)==0) delay(1);
        }
        if (!guards(b.p,n)) return false;
        Serial.printf("SCALE | %u KiB | PASS\n",static_cast<unsigned>(n/1024));
    }
    return true;
}
bool run(bool spark_ok) {
    if (!spark_ok) return false;
    Serial.printf("PSRAM | %u KiB total | %u KiB free | %u KiB largest block\n",
                  static_cast<unsigned>(ESP.getPsramSize()/1024),
                  static_cast<unsigned>(heap_caps_get_free_size(caps)/1024),
                  static_cast<unsigned>(heap_caps_get_largest_free_block(caps)/1024));
    if (!psramFound() || ESP.getPsramSize()<ATUM_TRANSFER_SIZE) return false;
    if (!small_bitmap(FLAME_1K)) { Serial.println("FLAME 1K | FAIL"); return false; }
    Serial.println("FLAME 1K | PASS");
    if (!small_bitmap(FLAME_2K)) { Serial.println("FLAME 2K | FAIL"); return false; }
    Serial.println("FLAME 2K | PASS");
    if (!transfer_stress()) { Serial.println("TRANSFER/STRESS | FAIL"); return false; }
    if (!scale()) { Serial.println("SCALE | FAIL"); return false; }
    Serial.printf("PSRAM free after tests | %u KiB\n",static_cast<unsigned>(heap_caps_get_free_size(caps)/1024));
    return true;
}
}
#ifdef ATUM_BURNER_ESP32S3
bool atum_esp32s3_flame_accepted() { return completed && accepted; }
#endif
void atum_esp32s3_flame_report() {
    if (completed) Serial.println(accepted ? "FLAME ACCEPTED | local PSRAM | 100/100 | Leave a sparkle." :
                                              "FLAME FAIL | see preceding diagnostics");
}
void atum_esp32s3_flame_run(bool spark_ok) {
    accepted=run(spark_ok);
    completed=true;
    atum_esp32s3_flame_report();
}
#endif
