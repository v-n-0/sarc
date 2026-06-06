#pragma once

#include <cstdint>
#include <vector>

class Checksum {
    public:
        static uint32_t CalculateChecksum(const std::vector<uint8_t>& data);
};
