#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace ConsoleUtils {
    std::string ReadLine(const std::string& title);
    int ReadInt(const std::string& title, int minValue, int maxValue, int defaultValue);
    std::vector<std::filesystem::path> SplitPaths(const std::string& text);
    std::string FormatSize(uint64_t bytes);
}
