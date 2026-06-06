#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct ProgramStats {
    uint32_t archivesCreated = 0;
    uint32_t archivesExtracted = 0;

    uint32_t archivesChecked = 0; 
    uint64_t totalSourceBytes = 0; 

    uint64_t totalArchiveBytes = 0;
};

enum class HistoryAction : uint32_t { // тип дії для запису в історії
    Create = 1,
    Extract = 2,
    Check = 3
};

struct HistoryRecord {
    HistoryAction action = HistoryAction::Create;
    std::string archivePath;
    int64_t timestamp = 0;
    bool success = false;
    uint32_t fileCount = 0;
    uint64_t originalSize = 0;
    uint64_t archiveSize = 0;
};

class AppStatistics {
    public:
        AppStatistics();

        void AddCreate(const std::string& archivePath, bool success, uint32_t fileCount, uint64_t originalSize, uint64_t archiveSize); // оновлює статистику створення архіву
        void AddExtract(const std::string& archivePath, bool success, uint32_t fileCount, uint64_t originalSize, uint64_t archiveSize); // оновлює статистику розпакування архіву
        void AddCheck(const std::string& archivePath, bool success, uint32_t fileCount, uint64_t originalSize, uint64_t archiveSize); // оновлює статистику перевірки архіву

        const ProgramStats& Stats() const;
        const std::vector<HistoryRecord>& History() const;
        std::string StoragePath() const;

    private:
        void AddRecord(HistoryAction action, const std::string& archivePath, bool success, uint32_t fileCount, uint64_t originalSize, uint64_t archiveSize); // додає дію в історію
        bool Load();
        bool Save() const;

        ProgramStats stats;
        std::vector<HistoryRecord> history;
        std::string storagePath;
};
