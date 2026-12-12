#ifdef ATUM_BURNER_ESP32S3
#include "target/esp32s3/bootloader.h"
#include <esp_heap_caps.h>
#include <stdio.h>
#include <string.h>

namespace {
constexpr uint32_t storage_size = 4096;
constexpr uint32_t page_size = 64;
constexpr uint32_t header_size = 20;
constexpr uint32_t max_code = 16 * 1024;
constexpr uint32_t machine = 5; // ESP32-S3 Xtensa LX7 windowed ABI.
void key(char* out, uint32_t address) {
    snprintf(out, 12, "p%04x", static_cast<unsigned>(address / page_size));
}
uint32_t le(const uint8_t* p, unsigned n) {
    uint32_t v = 0;
    for (unsigned i=0; i<n; ++i) v |= uint32_t(p[i]) << (8*i);
    return v;
}
uint32_t crc32(const uint8_t* p, uint32_t n) {
    uint32_t crc=0xffffffffu;
    for (uint32_t i=0; i<n; ++i) {
        crc ^= p[i];
        for (unsigned j=0; j<8; ++j)
            crc=(crc>>1)^((crc&1u)?0xedb88320u:0u);
    }
    return ~crc;
}
}

Esp32S3Bootloader::Esp32S3Bootloader(void* context) : context_(context) {
    opened_ = nvs_open("atum_cardadv", NVS_READWRITE, &handle_) == ESP_OK;
}
Esp32S3Bootloader::~Esp32S3Bootloader() {
    if (opened_) nvs_close(handle_);
}
bool Esp32S3Bootloader::tx(uint8_t byte) {
    if (full_) return false;
    byte_=byte; full_=true; return true;
}
bool Esp32S3Bootloader::rx(uint8_t* byte) {
    if (!byte || !full_) return false;
    *byte=byte_; full_=false; return true;
}
uint32_t Esp32S3Bootloader::capacity() const {
    return opened_ ? storage_size : 0;
}
bool Esp32S3Bootloader::load_page(uint32_t address, uint8_t* page) const {
    char name[12]; key(name,address);
    size_t n=page_size;
    const esp_err_t err=nvs_get_blob(handle_,name,page,&n);
    if (err==ESP_ERR_NVS_NOT_FOUND) {
        memset(page,0xff,page_size); return true;
    }
    return err==ESP_OK && n==page_size;
}
bool Esp32S3Bootloader::load(uint32_t address, uint8_t* data, uint32_t count) const {
    const uint32_t cap=capacity();
    if (!data || address>cap || count>cap-address) return false;
    uint8_t page[page_size];
    while (count) {
        if (!load_page(address,page)) return false;
        const uint32_t offset=address%page_size;
        const uint32_t left=page_size-offset;
        const uint32_t n=count<left?count:left;
        memcpy(data,page+offset,n);
        data+=n; address+=n; count-=n;
    }
    return true;
}
bool Esp32S3Bootloader::write(uint32_t address, uint8_t byte) {
    if (address>=capacity()) return false;
    uint8_t page[page_size];
    if (!load_page(address,page)) return false;
    char name[12]; key(name,address);
    page[address%page_size]=byte;
    return nvs_set_blob(handle_,name,page,sizeof page)==ESP_OK &&
           nvs_commit(handle_)==ESP_OK;
}
bool Esp32S3Bootloader::read(uint32_t address, uint8_t* byte) {
    uint8_t value;
    if (!byte || !load(address,&value,1)) return false;
    *byte=value; return true;
}
bool Esp32S3Bootloader::boot(uint32_t address, int32_t* result) {
    const uint32_t cap=capacity();
    if (!result || address>cap || cap-address<header_size) return false;
    uint8_t h[header_size];
    if (!load(address,h,sizeof h)) return false;
    const uint32_t version=le(h+4,2), size=le(h+8,4), entry=le(h+12,4);
    if (memcmp(h,"BOOT",4) || (version!=1 && version!=2) ||
        (version==2 && !context_) || le(h+6,2)!=machine ||
        !size || size>max_code || size>cap-address-header_size ||
        entry>=size || entry%4) return false;
    auto* staging=static_cast<uint8_t*>(heap_caps_malloc(size,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    if (!staging) return false;
    if (!load(address+header_size,staging,size) || crc32(staging,size)!=le(h+16,4)) {
        heap_caps_free(staging); return false;
    }
    // Executable internal IRAM is accessed only through aligned 32-bit words.
    // Staging is internal byte-addressable DRAM; no byte accesses to executable memory.
    const uint32_t rounded=(size+3u)&~3u;
    auto* exec=static_cast<uint32_t*>(heap_caps_malloc(rounded,
                       MALLOC_CAP_EXEC|MALLOC_CAP_INTERNAL|MALLOC_CAP_32BIT));
    if (!exec) { heap_caps_free(staging); return false; }
    volatile uint32_t* words=exec;
    for (uint32_t i=0;i<rounded;i+=4) {
        uint32_t word=0;
        for (unsigned j=0;j<4 && i+j<size;++j) word|=uint32_t(staging[i+j])<<(8*j);
        words[i/4]=word;
        if (words[i/4]!=word) {
            heap_caps_free(staging); heap_caps_free(exec); return false;
        }
    }
    heap_caps_free(staging);
    // Internal instruction RAM is not flash-cache mapped.
    asm volatile("memw\n\tisync" ::: "memory");
    using Entry=int32_t (*)();
    using ContextEntry=int32_t (*)(void*);
    const uintptr_t target=reinterpret_cast<uintptr_t>(exec)+entry;
    // Trusted local native image only; CRC32 is not authentication.
    const int32_t value=version==1 ? reinterpret_cast<Entry>(target)()
                                  : reinterpret_cast<ContextEntry>(target)(context_);
    heap_caps_free(exec);
    *result=value;
    return true;
}
#endif
