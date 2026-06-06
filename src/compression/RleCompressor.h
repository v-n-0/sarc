#pragma once

#include <cstdint>
#include <vector>

class RleCompressor {
    public:
        std::vector<uint8_t> Compress(const std::vector<uint8_t>& data);
        std::vector<uint8_t> Decompress(const std::vector<uint8_t>& data);
};
