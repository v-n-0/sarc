#pragma once

#include <filesystem>
#include <vector>

#include "filesystem/FileItem.h"

class FileCollector {
    public:
        std::vector<FileItem> CollectFiles(const std::vector<std::filesystem::path>& inputs) const;
};
