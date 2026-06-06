#pragma once

#include <string>

#include "archive_formats/SarcArchive.h"
#include "storage/AppStatistics.h"

class ConsoleApp {
    public:
        void Run();

    private:
        void ShowMainMenu() const;
        void CreateArchive();
        void ShowArchiveInfo();
        void ExtractArchive();
        void CheckArchive();
        void ShowStatistics() const;

        bool OpenArchive(const std::string& archivePath, SarcArchive& archive) const;
        void PrintArchiveInfo(const std::string& archivePath, const SarcArchive& archive) const;

        AppStatistics appStatistics;
};
