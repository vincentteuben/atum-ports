#include "acceptance.h"
#include "bootloader.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>
#include <iterator>

int main(int argc, char** argv)
{
    if (argc != 4) return 2;
    uint8_t mono[64];
    if (!spark(mono)) return 3;
    std::ifstream input(argv[1], std::ios::binary);
    std::vector<uint8_t> logo((std::istreambuf_iterator<char>(input)), {});
    std::vector<uint8_t> verified(512*512*2);
    if (!flame(logo.data(), logo.size(), verified.data()) || logo != verified) return 4;
    const bool install = std::strcmp(argv[3], "install") == 0;
    if (!install && std::strcmp(argv[3], "stored")) return 5;
    const char* status = burner(argv[2], install);
    std::puts(status);
    if (!std::strstr(status, "PASS | ARM64-INTERPRETED")) return 6;
    if (!install) {
        IPadBootloader device(argv[2], nullptr, false);
        if (device.write(0, 0)) return 7;
    }
    return 0;
}
