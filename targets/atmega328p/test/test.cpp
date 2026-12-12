#include <cassert>
#include <cstdio>
#include <cstring>
#include "image.h"

extern "C" {
#include "atum.h"
#include "transfer.h"
}

class Store : public Bootloader
{
public:
    uint8_t bytes[1024] = {};
    bool tx(uint8_t) override { return false; }
    bool rx(uint8_t*) override { return false; }
    uint32_t capacity() const override { return sizeof(bytes); }
    bool write(uint32_t a, uint8_t b) override
    {
        if (a >= capacity()) return false;
        bytes[a] = b;
        return true;
    }
    bool read(uint32_t a, uint8_t* b) override
    {
        if (a >= capacity() || !b) return false;
        *b = bytes[a];
        return true;
    }
    bool boot(uint32_t, int32_t*) override { return false; }
};

int main()
{
    assert(atum_boot() == 0x1337 && *atum_memory() == 0x1337);
    assert(atum_bitmap()[1] == 1 && atum_bitmap()[59] == 0xf0);
    uint8_t buffer[8] = {}, data[] = {1, 2, 3};
    assert(atum_receive(buffer, 8, 5, data, 3));
    assert(!atum_receive(buffer, 8, 6, data, 3));
    assert(!atum_receive(buffer, 8, 0, data, 0));
    assert(!atum_receive(nullptr, 8, 0, data, 3));

    Store store;
    uint8_t page[128];
    const uint8_t payload[] = {1, 2, 3, 4};
    const uint8_t header[] = {'B','O','O','T',1,0,6,0,4,0,0,0,0,0,0,0,
                             0xcd,0xfb,0x3c,0xb6};
    assert(Image::crc32(payload, 4) == 0xb63cfbcdUL);
    memcpy(store.bytes + 256, header, sizeof(header));
    memcpy(store.bytes + 276, payload, sizeof(payload));
    assert(Image::load(store, 256, page));
    assert(!memcmp(page, payload, 4));
    for (int i = 4; i < 128; ++i) assert(page[i] == 0xff);
    for (unsigned i = 0; i < sizeof(header) + sizeof(payload); ++i)
    {
        store.bytes[256 + i] ^= 1;
        assert(!Image::load(store, 256, page));
        store.bytes[256 + i] ^= 1;
    }
    assert(!Image::load(store, 256, nullptr));
    assert(!Image::load(store, 1024, page));
    assert(!Image::load(store, 0xffffffffUL, page));
    assert(!Image::load(store, 1005, page));
    assert(Image::load(store, 256, page));
    puts("Host SPARK / transfer / BOOT v1 parser PASS");
}
