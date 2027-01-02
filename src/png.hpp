#pragma once

#include <cstdint>
#include <vector>

inline void add_number(std::vector<unsigned char>& bytes, std::uint32_t adding) {
    for (int i = 24; i >= 0; i -= 8) {
        bytes.push_back((adding >> i) & 0xFF);
    }
}