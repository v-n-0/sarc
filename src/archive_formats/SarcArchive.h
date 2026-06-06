#pragma once

#include <string>
#include <vector>

#include "archive/ArchiveEntry.h"
#include "filesystem/FileItem.h"

class SarcArchive {
    public:
        bool Create(const std::vector<FileItem>& items, const std::string& archivePath, std::string* error = nullptr);

        bool Open(const std::string& archivePath, std::string* error = nullptr);
        bool Extract(const std::string& outputDir, std::string* error = nullptr) const;
        bool Check(std::string* error = nullptr) const;

        const std::vector<ArchiveEntry>& Entries() const;
        uint64_t TotalOriginalSize() const;
        uint64_t TotalStoredSize() const;

    private:
        bool ReadFileData(size_t index, std::vector<uint8_t>& data, std::string* error) const;

        std::string filePath;
        std::vector<ArchiveEntry> entries;
        std::vector<uint64_t> dataOffsets;
};
