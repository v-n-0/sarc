#include "archive_formats/SarcArchive.h"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>

#include "compression/RleCompressor.h"
#include "utils/Checksum.h"

namespace {
    constexpr uint32_t SarcVersion = 2;

    template <typename T>
    bool WriteValue(std::ofstream& archiveFile, const T& value) {
        archiveFile.write(reinterpret_cast<const char*>(&value), sizeof(T));

        return archiveFile.good();
    }

    template <typename T>
    bool ReadValue(std::ifstream& in, T& value) {
        in.read(reinterpret_cast<char*>(&value), sizeof(T));

        return in.good();
    }

    bool WriteString(std::ofstream& archiveFile, const std::string& text) {
        if (text.size() > std::numeric_limits<uint32_t>::max()) {
            return false;
        }

        uint32_t size = static_cast<uint32_t>(text.size());

        if (!WriteValue(archiveFile, size)) {
            return false;
        }

        if (size > 0) {
            archiveFile.write(text.data(), size);
        }

        return archiveFile.good();
    }

    bool ReadString(std::ifstream& in, std::string& text) {
        uint32_t size = 0;

        if (!ReadValue(in, size)) {
            return false;
        }

        text.assign(size, '\0');

        if (size > 0) {
            in.read(&text[0], size);
        }

        return in.good();
    }

    std::vector<uint8_t> ReadFile(const std::filesystem::path& path, std::string* error) {
        std::ifstream in(path, std::ios::binary);

        if (!in.is_open()) {
            if (error) {
                *error = "Не вдалося відкрити файл: " + path.u8string();
            }

            return {};
        }

        std::error_code fileError;
        uint64_t fileSize = std::filesystem::file_size(path, fileError);

        if (fileError || fileSize > static_cast<uint64_t>(std::numeric_limits<size_t>::max())) {
            if (error) {
                *error = "Не вдалося прочитати розмір файлу: " + path.u8string();
            }

            return {};
        }

        std::vector<uint8_t> data(static_cast<size_t>(fileSize));

        if (!data.empty()) {
            in.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
        }

        if (!in.good() && !in.eof()) {
            if (error) {
                *error = "Помилка читання файлу: " + path.u8string();
            }

            return {};
        }

        return data;
    }

    // перевіряємо шлях, щоб під час розпакування файл не вийшов за межі вибраної папки
    bool IsSafeArchivePath(const std::string& path) {
        if (path.empty()) {
            return false;
        }

        if (path[0] == '/' || path[0] == '\\') {
            return false;
        }

        if (path.size() > 1 && path[1] == ':') {
            return false;
        }

        std::string normalized = path;
        std::replace(normalized.begin(), normalized.end(), '\\', '/');
        std::stringstream stream(normalized);
        std::string part;

        while (std::getline(stream, part, '/')) {
            if (part == "..") {
                return false;
            }
        }

        return true;
    }
}

bool SarcArchive::Create(const std::vector<FileItem>& items, const std::string& archivePath, std::string* error) {
    if (items.empty()) {
        if (error) {
            *error = "Немає файлів для архівації";
        }

        return false;
    }

    struct PreparedItem {
        ArchiveEntry entry;
        std::vector<uint8_t> storedData;
    };

    RleCompressor rle;
    std::vector<PreparedItem> prepared;

    prepared.reserve(items.size());

    for (const auto& item : items) {
        PreparedItem preparedItem;

        preparedItem.entry = item.IsFolder() ? ArchiveEntry::Folder(item.ArchivePath()) : ArchiveEntry::File(item.ArchivePath());

        std::string normalizedPath = preparedItem.entry.Path();
        std::replace(normalizedPath.begin(), normalizedPath.end(), '\\', '/');
        preparedItem.entry.SetPath(std::move(normalizedPath));

        if (item.IsFolder()) {
            prepared.push_back(std::move(preparedItem));

            continue;
        }

        std::string readError;
        std::vector<uint8_t> original = ReadFile(item.FullPath(), &readError);

        if (!readError.empty()) {
            if (error) {
                *error = readError;
            }

            return false;
        }

        std::vector<uint8_t> dataToWrite = original;

        ArchiveEntry::CompressionMethod compression = ArchiveEntry::CompressionMethod::None;

        if (!original.empty()) {
            std::vector<uint8_t> compressed = rle.Compress(original);

            if (!compressed.empty() && compressed.size() < original.size()) {
                dataToWrite = std::move(compressed);
                compression = ArchiveEntry::CompressionMethod::Rle;
            }
        }

        preparedItem.entry.SetStorageInfo(original.size(), dataToWrite.size(), Checksum::CalculateChecksum(original), compression);
        preparedItem.storedData = std::move(dataToWrite);

        prepared.push_back(std::move(preparedItem));
    }

    std::ofstream archiveFile(std::filesystem::u8path(archivePath), std::ios::binary | std::ios::trunc);

    if (!archiveFile.is_open()) {
        if (error) {
            *error = "Не вдалося створити архів";
        }

        return false;
    }

    uint32_t count = static_cast<uint32_t>(prepared.size());
    uint64_t metadataSize = 0;

    for (const auto& item : prepared) {
        metadataSize += 4 + item.entry.Path().size();
        metadataSize += 1 + 8 + 8 + 4 + 2 + 8;
    }

    uint64_t dataOffset = 12 + metadataSize;

    archiveFile.write("SARC", 4);

    if (!WriteValue(archiveFile, SarcVersion) || !WriteValue(archiveFile, count)) {
        if (error) {
            *error = "Не вдалося записати заголовок архіву";
        }

        return false;
    }

    for (auto& item : prepared) {
        uint8_t isFolder = item.entry.IsFolder() ? 1 : 0;
        uint64_t offset = item.entry.IsFolder() ? 0 : dataOffset;
        uint16_t compression = static_cast<uint16_t>(item.entry.Compression());

        if (!WriteString(archiveFile, item.entry.Path()) || !WriteValue(archiveFile, isFolder) || !WriteValue(archiveFile, item.entry.OriginalSize()) || !WriteValue(archiveFile, item.entry.StoredSize()) || !WriteValue(archiveFile, item.entry.Checksum()) || !WriteValue(archiveFile, compression) || !WriteValue(archiveFile, offset)) {
            if (error) {
                *error = "Не вдалося записати опис файлу";
            }

            return false;
        }

        if (!item.entry.IsFolder()) {
            dataOffset += item.entry.StoredSize();
        }
    }

    for (const auto& item : prepared) {
        if (!item.storedData.empty()) {
            archiveFile.write(reinterpret_cast<const char*>(item.storedData.data()), static_cast<std::streamsize>(item.storedData.size()));
        }

        if (!archiveFile.good()) {
            if (error) {
                *error = "Не вдалося записати дані файлу";
            }

            return false;
        }
    }

    filePath = archivePath;
    entries.clear();
    dataOffsets.clear();
    for (const auto& item : prepared) {
        entries.push_back(item.entry);
        dataOffsets.push_back(0);
    }

    return true;
}

bool SarcArchive::Open(const std::string& archivePath, std::string* error) {
    entries.clear();
    dataOffsets.clear();

    std::ifstream in(std::filesystem::u8path(archivePath), std::ios::binary);

    if (!in.is_open()) {
        if (error) {
            *error = "Не вдалося відкрити архів";
        }

        return false;
    }

    char magic[4] = {};

    in.read(magic, 4);

    if (!in.good() || std::string(magic, 4) != "SARC") {
        if (error) {
            *error = "Це не SARC архів";
        }

        return false;
    }

    uint32_t version = 0;
    uint32_t count = 0;

    if (!ReadValue(in, version) || !ReadValue(in, count)) {
        if (error) {
            *error = "Пошкоджений заголовок SARC";
        }

        return false;
    }

    if (version != SarcVersion) {
        if (error) {
            *error = "Непідтримувана версія SARC";
        }

        return false;
    }

    entries.reserve(count);
    dataOffsets.reserve(count);
    for (uint32_t index = 0; index < count; ++index) {
        ArchiveEntry entry;
        uint8_t isFolder = 0;
        uint64_t offset = 0;

        std::string path;
        uint64_t originalSize = 0;
        uint64_t storedSize = 0;
        uint32_t checksum = 0;
        uint16_t compression = 0;

        if (!ReadString(in, path) || !ReadValue(in, isFolder) || !ReadValue(in, originalSize) || !ReadValue(in, storedSize) || !ReadValue(in, checksum) || !ReadValue(in, compression) || !ReadValue(in, offset)) {
            if (error) {
                *error = "Пошкоджений опис файлу в архіві";
            }

            return false;
        }

        entry = isFolder != 0 ? ArchiveEntry::Folder(std::move(path)) : ArchiveEntry::File(std::move(path));
        entry.SetStorageInfo(originalSize, storedSize, checksum, static_cast<ArchiveEntry::CompressionMethod>(compression));

        entries.push_back(entry);
        dataOffsets.push_back(offset);
    }

    filePath = archivePath;

    return true;
}

bool SarcArchive::ReadFileData(size_t index, std::vector<uint8_t>& data, std::string* error) const {
    if (index >= entries.size()) {
        if (error) {
            *error = "Неправильний індекс файлу";
        }

        return false;
    }

    const ArchiveEntry& entry = entries[index];

    data.clear();

    if (entry.IsFolder()) {
        return true;
    }

    std::ifstream in(std::filesystem::u8path(filePath), std::ios::binary);

    if (!in.is_open()) {
        if (error) {
            *error = "Не вдалося відкрити архів";
        }

        return false;
    }

    in.seekg(static_cast<std::streamoff>(dataOffsets[index]), std::ios::beg);

    if (!in.good()) {
        if (error) {
            *error = "Не вдалося перейти до файлу: " + entry.Path();
        }

        return false;
    }

    data.resize(static_cast<size_t>(entry.StoredSize()));

    if (!data.empty()) {
        in.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
    }

    if (!in.good() && !in.eof()) {
        if (error) {
            *error = "Помилка читання даних: " + entry.Path();
        }

        return false;
    }

    if (entry.Compression() == ArchiveEntry::CompressionMethod::Rle) {
        try {
            RleCompressor rle;
            data = rle.Decompress(data);
        } catch (const std::exception& e) {
            if (error) {
                *error = "Помилка розпакування RLE у файлі " + entry.Path() + ": " + e.what();
            }

            return false;
        }
    } else if (entry.Compression() != ArchiveEntry::CompressionMethod::None) {
        if (error) {
            *error = "Невідомий метод стиснення у файлі: " + entry.Path();
        }

        return false;
    }

    if (Checksum::CalculateChecksum(data) != entry.Checksum()) {
        if (error) {
            *error = "Контрольна сума не збігається: " + entry.Path();
        }

        return false;
    }

    return true;
}

bool SarcArchive::Extract(const std::string& outputDir, std::string* error) const {
    if (entries.empty()) {
        if (error) {
            *error = "Архів порожній";
        }

        return false;
    }

    std::filesystem::path root = std::filesystem::u8path(outputDir);
    std::error_code fileError;

    std::filesystem::create_directories(root, fileError);

    if (fileError) {
        if (error) {
            *error = "Не вдалося створити папку для розпакування";
        }

        return false;
    }

    for (size_t index = 0; index < entries.size(); ++index) {
        const ArchiveEntry& entry = entries[index];
        if (!IsSafeArchivePath(entry.Path())) {
            if (error) {
                *error = "Небезпечний шлях у архіві: " + entry.Path();
            }

            return false;
        }

        std::filesystem::path fullPath = root / std::filesystem::u8path(entry.Path());

        if (entry.IsFolder()) {
            std::filesystem::create_directories(fullPath, fileError);

            continue;
        }

        std::vector<uint8_t> data;

        if (!ReadFileData(index, data, error)) {
            return false;
        }

        std::filesystem::create_directories(fullPath.parent_path(), fileError);

        std::ofstream archiveFile(fullPath, std::ios::binary | std::ios::trunc);

        if (!archiveFile.is_open()) {
            if (error) {
                *error = "Не вдалося створити файл: " + entry.Path();
            }

            return false;
        }

        if (!data.empty()) {
            archiveFile.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        }

        if (!archiveFile.good()) {
            if (error) {
                *error = "Помилка запису файлу: " + entry.Path();
            }

            return false;
        }
    }

    return true;
}

bool SarcArchive::Check(std::string* error) const {
    for (size_t index = 0; index < entries.size(); ++index) {
        if (entries[index].IsFolder()) {
            continue;
        }

        std::vector<uint8_t> data;

        if (!ReadFileData(index, data, error)) {
            return false;
        }
    }

    return true;
}

const std::vector<ArchiveEntry>& SarcArchive::Entries() const {
    return entries;
}

uint64_t SarcArchive::TotalOriginalSize() const {
    uint64_t total = 0;

    for (const auto& entry : entries) {
        if (entry.IsFile()) {
            total += entry.OriginalSize();
        }
    }

    return total;
}

uint64_t SarcArchive::TotalStoredSize() const {
    uint64_t total = 0;

    for (const auto& entry : entries) {
        if (entry.IsFile()) {
            total += entry.StoredSize();
        }
    }

    return total;
}
