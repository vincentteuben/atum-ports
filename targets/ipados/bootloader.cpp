#include "bootloader.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <cstring>

namespace
{
    constexpr uint32_t STORAGE = 1024u * 1024u;
    constexpr uint32_t HEADER = 20;
    constexpr uint32_t LIMIT = 64;

    uint32_t le(const uint8_t* p, unsigned n)
    {
        uint32_t result = 0;
        for (unsigned i = 0; i < n; ++i) result |= uint32_t(p[i]) << (8 * i);
        return result;
    }

    uint32_t crc32(const uint8_t* data, uint32_t size)
    {
        uint32_t crc = 0xffffffffu;
        for (uint32_t i = 0; i < size; ++i)
        {
            crc ^= data[i];
            for (unsigned j = 0; j < 8; ++j)
                crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
        }
        return ~crc;
    }

    // Deliberately small A64 interpreter. No host pointers in guest registers,
    // no branch, syscall or executable memory. Only the v2 context cell exists.
    // Stage mutations are committed only after a valid terminal RET.
    bool execute(const uint8_t* code, uint32_t size, uint32_t entry,
                 uint32_t version, int32_t* context, int32_t* result)
    {
        uint32_t w[31] = {};
        bool contextAddress = version == 2;
        uint32_t cell = contextAddress ? static_cast<uint32_t>(*context) : 0;
        for (uint32_t pc = entry; pc < size; pc += 4)
        {
            const uint32_t op = le(code + pc, 4);
            const unsigned rd = op & 31u, rn = (op >> 5) & 31u;
            if (op == 0xd65f03c0u)
            {
                if (pc + 4 != size) return false;
                int32_t value;
                std::memcpy(&value, &w[0], sizeof value);
                if (version == 2) std::memcpy(context, &cell, sizeof cell);
                *result = value;
                return true;
            }
            if (rd == 31) return false;

            if ((op & 0xffe00000u) == 0x52800000u) // MOVZ Wd, #imm16
                w[rd] = (op >> 5) & 0xffffu;
            else if ((op & 0xffc00000u) == 0x11000000u && rn < 31 &&
                     !(rn == 0 && contextAddress)) // ADD Wd, Wn, #imm12
                w[rd] = w[rn] + ((op >> 10) & 0xfffu);
            else if ((op & 0xffffffe0u) == 0xb9400000u && contextAddress)
                w[rd] = cell; // LDR Wd, [X0]
            else if ((op & 0xffffffe0u) == 0xb9000000u && contextAddress && rd != 0)
            {
                cell = w[rd]; // STR Wd, [X0]
                continue;
            }
            else return false;

            if (rd == 0) contextAddress = false;
        }
        return false;
    }
}

IPadBootloader::IPadBootloader(const char* path, int32_t* context, bool install)
    : context_(context), writable_(install)
{
    if (!path || !*path) return;
    fd_ = open(path, (install ? O_RDWR | O_CREAT : O_RDONLY) | O_CLOEXEC, 0600);
    if (fd_ < 0) return;
    struct stat s{};
    if (fstat(fd_, &s) || !S_ISREG(s.st_mode) ||
        (s.st_size != STORAGE &&
         (!install || s.st_size != 0 || ftruncate(fd_, STORAGE) || fsync(fd_))))
    {
        close(fd_);
        fd_ = -1;
    }
}

IPadBootloader::~IPadBootloader()
{
    if (fd_ >= 0) close(fd_);
}

bool IPadBootloader::tx(uint8_t byte)
{
    if (full_) return false;
    byte_ = byte;
    full_ = true;
    return true;
}

bool IPadBootloader::rx(uint8_t* byte)
{
    if (!byte || !full_) return false;
    *byte = byte_;
    full_ = false;
    return true;
}

uint32_t IPadBootloader::capacity() const
{
    return fd_ >= 0 ? STORAGE : 0;
}

bool IPadBootloader::write(uint32_t address, uint8_t byte)
{
    return writable_ && address < capacity() &&
           pwrite(fd_, &byte, 1, address) == 1 && fsync(fd_) == 0;
}

bool IPadBootloader::read(uint32_t address, uint8_t* byte)
{
    if (!byte || address >= capacity()) return false;
    uint8_t value;
    if (pread(fd_, &value, 1, address) != 1) return false;
    *byte = value;
    return true;
}

bool IPadBootloader::boot(uint32_t address, int32_t* result)
{
    const uint32_t cap = capacity();
    if (!result || address > cap || cap - address < HEADER) return false;
    uint8_t h[HEADER];
    if (pread(fd_, h, HEADER, address) != HEADER) return false;

    const uint32_t version = le(h + 4, 2);
    const uint32_t size = le(h + 8, 4), entry = le(h + 12, 4);
    if (std::memcmp(h, "BOOT", 4) || (version != 1 && version != 2) ||
        (version == 2 && !context_) || le(h + 6, 2) != 2 ||
        !size || size > LIMIT || size > cap - address - HEADER ||
        size % 4 || entry >= size || entry % 4) return false;

    uint8_t code[LIMIT];
    if (pread(fd_, code, size, address + HEADER) != static_cast<ssize_t>(size) ||
        crc32(code, size) != le(h + 16, 4)) return false;

    return execute(code, size, entry, version, context_, result);
}
