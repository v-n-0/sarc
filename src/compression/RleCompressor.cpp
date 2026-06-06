#include "compression/RleCompressor.h"

#include <stdexcept>

std::vector<uint8_t> RleCompressor::Compress(const std::vector<uint8_t>& data) {
    std::vector<uint8_t> result;

    if (data.empty()) {
        return result;
    }

    result.reserve(data.size());

    size_t index = 0;

    while (index < data.size()) {
        uint8_t value = data[index];
        size_t repeatCount = 1;

        while (index + repeatCount < data.size() && data[index + repeatCount] == value && repeatCount < 255) {
            repeatCount++;
        }

        result.push_back(static_cast<uint8_t>(repeatCount));
        result.push_back(value);

        if (result.size() >= data.size()) {
            return {};
        }

        index += repeatCount;
    }

    return result;
}

std::vector<uint8_t> RleCompressor::Decompress(const std::vector<uint8_t>& data) {
    std::vector<uint8_t> result;

    if (data.empty()) {
        return result;
    }

    if (data.size() % 2 != 0) {
        throw std::runtime_error("Неправильні RLE дані");
    }

    result.reserve(data.size());

    const size_t maxDecompressedSize = 1024LL * 1024 * 1024 * 2;

    for (size_t index = 0; index < data.size(); index += 2) {
        uint8_t repeatCount = data[index];
        uint8_t value = data[index + 1];

        if (result.size() + repeatCount > maxDecompressedSize) {
            throw std::runtime_error("Розпакований розмір перевищує обмеження");
        }

        result.insert(result.end(), repeatCount, value);
    }

    return result;
}
