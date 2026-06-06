#include "utils/ConsoleUtils.h"

#include <iomanip>
#include <iostream>
#include <sstream>

namespace {
    // видаляємо пробіли, табуляції(TAB), переноси рядків та лапки з початку і кінця рядка
    std::string Trim(std::string text) {
        size_t first = text.find_first_not_of(" \t\r\n\"");

        if (first == std::string::npos) {
            return "";
        }

        size_t last = text.find_last_not_of(" \t\r\n\"");

        return text.substr(first, last - first + 1);
    }
}

std::string ConsoleUtils::ReadLine(const std::string& title) {
    std::cout << title << ": ";
    std::cout.flush();

    std::string text;

    std::getline(std::cin, text);

    return Trim(text);
}

int ConsoleUtils::ReadInt(const std::string& title, int minValue, int maxValue, int defaultValue) {
    while (true) {
        std::cout << title << " [" << defaultValue << "]: ";
        std::cout.flush();

        std::string text;

        std::getline(std::cin, text);
        text = Trim(text);

        if (text.empty()) {
            return defaultValue;
        }

        std::stringstream stream(text);
        int value = 0;

        stream >> value;

        if (!stream.fail() && value >= minValue && value <= maxValue) {
            return value;
        }

        std::cout << "Введіть число від " << minValue << " до " << maxValue << ".\n";
    }
}

std::vector<std::filesystem::path> ConsoleUtils::SplitPaths(const std::string& text) {
    std::string normalized = text;

    for (char& ch : normalized) {
        if (ch == ';') {
            ch = ',';
        }
    }

    std::vector<std::filesystem::path> result;
    std::stringstream stream(normalized);
    std::string item;

    while (std::getline(stream, item, ',')) {
        item = Trim(item);

        if (!item.empty()) {
            result.push_back(std::filesystem::u8path(item));
        }
    }

    return result;
}

std::string ConsoleUtils::FormatSize(uint64_t bytes) {
    const char* names[] = {"Б", "КБ", "МБ", "ГБ"};
    double value = static_cast<double>(bytes);
    int index = 0;

    while (value >= 1024.0 && index < 3) {
        value /= 1024.0;
        index++;
    }

    std::ostringstream stream;

    stream << std::fixed << std::setprecision(index == 0 ? 0 : 2) << value << " " << names[index];

    return stream.str();
}
