#pragma once

#include <stdint.h>
#include <stddef.h>

bool spark(uint8_t* bitmap);
bool flame(const uint8_t* logo, size_t size, uint8_t* verified);
const char* burner(const char* path, bool install);
