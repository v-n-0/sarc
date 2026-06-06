#include "archive/ArchiveEntry.h"

#include <utility>

namespace {
    std::string ExtractName(const std::string& path) {
        size_t position = path.find_last_of("/\\");

        if (position == std::string::npos) {
            return path;
        }

        return path.substr(position + 1);
    }
}

ArchiveEntry::ArchiveEntry(std::string pathValue, Type typeValue)
    : path(std::move(pathValue)),
      name(ExtractName(path)),
      type(typeValue) {
}

ArchiveEntry ArchiveEntry::File(std::string path) {
    return ArchiveEntry(std::move(path), Type::File);
}

ArchiveEntry ArchiveEntry::Folder(std::string path) {
    return ArchiveEntry(std::move(path), Type::Folder);
}

const std::string& ArchiveEntry::Path() const {
    return path;
}

const std::string& ArchiveEntry::Name() const {
    return name;
}

void ArchiveEntry::SetPath(std::string newPath) {
    path = std::move(newPath);
    name = ExtractName(path);
}

ArchiveEntry::Type ArchiveEntry::EntryType() const {
    return type;
}

bool ArchiveEntry::IsFile() const {
    return type == Type::File;
}

bool ArchiveEntry::IsFolder() const {
    return type == Type::Folder;
}

uint64_t ArchiveEntry::OriginalSize() const {
    return originalSize;
}

uint64_t ArchiveEntry::StoredSize() const {
    return storedSize;
}

uint32_t ArchiveEntry::Checksum() const {
    return checksum;
}

ArchiveEntry::CompressionMethod ArchiveEntry::Compression() const {
    return compression;
}

void ArchiveEntry::SetStorageInfo(uint64_t originalSizeValue, uint64_t storedSizeValue, uint32_t checksumValue, CompressionMethod compressionValue) {
    originalSize = originalSizeValue;
    storedSize = storedSizeValue;
    checksum = checksumValue;
    compression = compressionValue;
}
