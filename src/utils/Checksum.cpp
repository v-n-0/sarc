#include "utils/Checksum.h"

// контрольна сума для перевірки файлу
uint32_t Checksum::CalculateChecksum(const std::vector<uint8_t>& data) {
    uint32_t hash = 2166136261u;

    for (uint8_t byte : data) {
        hash ^= byte;
        hash *= 16777619u;
    }

    return hash;
}
