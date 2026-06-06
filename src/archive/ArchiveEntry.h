#pragma once

#include <cstdint>
#include <string>

class ArchiveEntry {
    public:
        enum class Type : uint8_t {
            File = 0,
            Folder = 1
        };

        enum class CompressionMethod : uint16_t {
            None = 0,
            Rle = 1
        };

        ArchiveEntry() = default;
        ArchiveEntry(std::string path, Type type);

        static ArchiveEntry File(std::string path);
        static ArchiveEntry Folder(std::string path);

        const std::string& Path() const;
        const std::string& Name() const;
        void SetPath(std::string newPath);

        Type EntryType() const;
        bool IsFile() const;
        bool IsFolder() const;

        uint64_t OriginalSize() const;
        uint64_t StoredSize() const;
        uint32_t Checksum() const;
        CompressionMethod Compression() const;

        void SetStorageInfo(uint64_t originalSize, uint64_t storedSize, uint32_t checksum, CompressionMethod compression);

    private:
        std::string path;
        std::string name;
        Type type = Type::File;
        uint64_t originalSize = 0;
        uint64_t storedSize = 0;
        uint32_t checksum = 0;
        CompressionMethod compression = CompressionMethod::None;
};
