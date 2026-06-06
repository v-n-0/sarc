#include "storage/AppStatistics.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>

namespace {
    constexpr char StatsMagic[8] = {'S', 'A', 'R', 'C', 'S', 'T', 'A', 'T'};
    constexpr uint32_t StatsVersion = 1;
    constexpr uint32_t MaxHistoryRecords = 5;
    constexpr size_t PathSize = 260;

    struct FileHeader {
        char magic[8] = {};
        uint32_t version = 0;
        ProgramStats stats;
        uint32_t historyCount = 0;
    };

    struct FileHistoryRecord {
        uint32_t action = 0;
        char archivePath[PathSize] = {};
        int64_t timestamp = 0;
        uint8_t success = 0;
        uint32_t fileCount = 0;
        uint64_t originalSize = 0;
        uint64_t archiveSize = 0;
    };

    template <typename T>
    bool WriteValue(std::ofstream& out, const T& value) {
        out.write(reinterpret_cast<const char*>(&value), sizeof(T));

        return out.good();
    }

    template <typename T>
    bool ReadValue(std::ifstream& in, T& value) {
        in.read(reinterpret_cast<char*>(&value), sizeof(T));

        return in.good();
    }

    std::string DefaultStoragePath() {
        return (std::filesystem::current_path() / "sarc_stats.dat").u8string();
    }

    void CopyPath(char (&target)[PathSize], const std::string& source) {
        std::memset(target, 0, PathSize);

        if (!source.empty()) {
            std::strncpy(target, source.c_str(), PathSize - 1);
        }
    }

    bool IsKnownAction(uint32_t action) {
        return action == static_cast<uint32_t>(HistoryAction::Create) || action == static_cast<uint32_t>(HistoryAction::Extract) || action == static_cast<uint32_t>(HistoryAction::Check);
    }
}

AppStatistics::AppStatistics()
    : storagePath(DefaultStoragePath()) {
    Load();
}

void AppStatistics::AddCreate(const std::string& archivePath, bool success, uint32_t fileCount, uint64_t originalSize, uint64_t archiveSize) {
    if (success) {
        stats.archivesCreated++;
        stats.totalSourceBytes += originalSize;
        stats.totalArchiveBytes += archiveSize;
    }

    AddRecord(HistoryAction::Create, archivePath, success, fileCount, originalSize, archiveSize);
}

void AppStatistics::AddExtract(const std::string& archivePath, bool success, uint32_t fileCount, uint64_t originalSize, uint64_t archiveSize) {
    if (success) {
        stats.archivesExtracted++;
    }

    AddRecord(HistoryAction::Extract, archivePath, success, fileCount, originalSize, archiveSize);
}

void AppStatistics::AddCheck(const std::string& archivePath, bool success, uint32_t fileCount, uint64_t originalSize, uint64_t archiveSize) {
    if (success) {
        stats.archivesChecked++;
    }

    AddRecord(HistoryAction::Check, archivePath, success, fileCount, originalSize, archiveSize);
}

const ProgramStats& AppStatistics::Stats() const {
    return stats;
}

const std::vector<HistoryRecord>& AppStatistics::History() const {
    return history;
}

std::string AppStatistics::StoragePath() const {
    return storagePath;
}

void AppStatistics::AddRecord(HistoryAction action, const std::string& archivePath, bool success, uint32_t fileCount, uint64_t originalSize, uint64_t archiveSize) {
    HistoryRecord record;

    record.action = action;
    record.archivePath = archivePath;
    record.timestamp = static_cast<int64_t>(std::time(nullptr));
    record.success = success;
    record.fileCount = fileCount;
    record.originalSize = originalSize;
    record.archiveSize = archiveSize;

    history.insert(history.begin(), record);

    if (history.size() > MaxHistoryRecords) {
        history.resize(MaxHistoryRecords);
    }

    Save();
}

bool AppStatistics::Load() {
    stats = {};
    history.clear();

    std::ifstream in(std::filesystem::u8path(storagePath), std::ios::binary);

    if (!in.is_open()) {
        return false;
    }

    FileHeader header;

    if (!ReadValue(in, header) || std::memcmp(header.magic, StatsMagic, sizeof(StatsMagic)) != 0 || header.version != StatsVersion) {
        return false;
    }

    stats = header.stats;

    uint32_t count = std::min(header.historyCount, MaxHistoryRecords);

    history.reserve(count);

    for (uint32_t index = 0; index < count; ++index) {
        FileHistoryRecord fileRecord;

        if (!ReadValue(in, fileRecord) || !IsKnownAction(fileRecord.action)) {
            stats = {};
            history.clear();

            return false;
        }

        HistoryRecord record;

        record.action = static_cast<HistoryAction>(fileRecord.action);
        record.archivePath = fileRecord.archivePath;
        record.timestamp = fileRecord.timestamp;
        record.success = fileRecord.success != 0;
        record.fileCount = fileRecord.fileCount;
        record.originalSize = fileRecord.originalSize;
        record.archiveSize = fileRecord.archiveSize;

        history.push_back(record);
    }

    return true;
}

bool AppStatistics::Save() const {
    std::ofstream out(std::filesystem::u8path(storagePath), std::ios::binary | std::ios::trunc);

    if (!out.is_open()) {
        return false;
    }

    FileHeader header;

    std::memcpy(header.magic, StatsMagic, sizeof(StatsMagic));
    header.version = StatsVersion;
    header.stats = stats;
    header.historyCount = static_cast<uint32_t>(std::min<size_t>(history.size(), MaxHistoryRecords));

    if (!WriteValue(out, header)) {
        return false;
    }

    for (uint32_t index = 0; index < header.historyCount; ++index) {
        const HistoryRecord& record = history[index];
        FileHistoryRecord fileRecord;

        fileRecord.action = static_cast<uint32_t>(record.action);
        CopyPath(fileRecord.archivePath, record.archivePath);
        fileRecord.timestamp = record.timestamp;
        fileRecord.success = record.success ? 1 : 0;
        fileRecord.fileCount = record.fileCount;
        fileRecord.originalSize = record.originalSize;
        fileRecord.archiveSize = record.archiveSize;

        if (!WriteValue(out, fileRecord)) {
            return false;
        }
    }

    return true;
}
