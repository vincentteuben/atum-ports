#if defined(ATUM_BURNER_NULL) || defined(ATUM_BURNER_UBUNTU)
#include "target/posix/bootloader.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <cstring>
#include <vector>

namespace {
constexpr uint32_t storage_size = 1024u * 1024u;
constexpr uint32_t header_size = 20;
#if defined(__x86_64__)
constexpr uint16_t machine = 1;
#elif defined(__aarch64__)
constexpr uint16_t machine = 2;
#else
#error Unsupported native BURNER CPU
#endif

uint32_t le(const uint8_t* p, unsigned n)
{
    uint32_t result = 0;
    for (unsigned i = 0; i < n; ++i) result |= uint32_t(p[i]) << (8 * i);
    return result;
}

uint32_t crc32(const uint8_t* data, uint32_t size)
{
    uint32_t crc = 0xffffffffu;
    for (uint32_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (unsigned j = 0; j < 8; ++j)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
    }
    return ~crc;
}
}

PosixBootloader::PosixBootloader(const char* path, void* context) : context_(context)
{
    if (!path || !*path) return;
    fd_ = open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    if (fd_ < 0) return;
    struct stat s{};
    if (fstat(fd_, &s) || !S_ISREG(s.st_mode) ||
        (s.st_size != storage_size &&
         (s.st_size != 0 || ftruncate(fd_, storage_size) || fsync(fd_)))) {
        close(fd_);
        fd_ = -1;
    }
}

PosixBootloader::~PosixBootloader()
{
    if (fd_ >= 0) close(fd_);
}

bool PosixBootloader::tx(uint8_t byte)
{
    if (full_) return false;
    byte_ = byte;
    full_ = true;
    return true;
}

bool PosixBootloader::rx(uint8_t* byte)
{
    if (!byte || !full_) return false;
    *byte = byte_;
    full_ = false;
    return true;
}

uint32_t PosixBootloader::capacity() const
{
    return fd_ >= 0 ? storage_size : 0;
}

bool PosixBootloader::write(uint32_t address, uint8_t byte)
{
    return address < capacity() && pwrite(fd_, &byte, 1, address) == 1 &&
           fsync(fd_) == 0;
}

bool PosixBootloader::read(uint32_t address, uint8_t* byte)
{
    if (!byte || address >= capacity()) return false;
    uint8_t value;
    if (pread(fd_, &value, 1, address) != 1) return false;
    *byte = value;
    return true;
}

bool PosixBootloader::boot(uint32_t address, int32_t* result)
{
    const uint32_t cap = capacity();
    if (!result || address > cap || cap - address < header_size) return false;
    uint8_t h[header_size];
    if (pread(fd_, h, sizeof h, address) != static_cast<ssize_t>(sizeof h)) return false;
    const uint32_t version = le(h+4, 2);
    if (std::memcmp(h, "BOOT", 4) || (version != 1 && version != 2) ||
        (version == 2 && !context_) || le(h+6, 2) != machine) return false;
    const uint32_t size = le(h+8, 4), entry = le(h+12, 4);
    if (!size || size > cap - address - header_size || entry >= size) return false;
#if defined(__aarch64__)
    if (entry % 4) return false;
#endif
    std::vector<uint8_t> payload(size);
    if (pread(fd_, payload.data(), size, address + header_size) != static_cast<ssize_t>(size) ||
        crc32(payload.data(), size) != le(h+16, 4)) return false;

    // Trusted local native image; CRC is not an authenticity mechanism.
    void* memory = mmap(nullptr, size, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (memory == MAP_FAILED) return false;
    std::memcpy(memory, payload.data(), size);
    auto* code = static_cast<char*>(memory);
    __builtin___clear_cache(code, code + size);
    if (mprotect(memory, size, PROT_READ | PROT_EXEC)) {
        munmap(memory, size);
        return false;
    }
    using Entry = int32_t (*)();
    using ContextEntry = int32_t (*)(void*);
    const int32_t value = version == 1 ? reinterpret_cast<Entry>(code + entry)()
        : reinterpret_cast<ContextEntry>(code + entry)(context_);
    munmap(memory, size);
    *result = value;
    return true;
}
#endif
