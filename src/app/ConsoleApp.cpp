#include "app/ConsoleApp.h"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

#include "filesystem/FileCollector.h"
#include "utils/ConsoleUtils.h"

namespace {
    // перевіряємо розширення, щоб програма відкривала тільки наш формат архіву
    bool HasSarcExtension(const std::string& path) {
        std::filesystem::path fsPath = std::filesystem::u8path(path);
        std::string ext = fsPath.extension().u8string();

        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });

        return ext == ".sarc";
    }

    std::string AddSarcExtension(const std::string& path) {
        if (HasSarcExtension(path)) {
            return path;
        }

        return path + ".sarc";
    }

    uint64_t CountFiles(const std::vector<ArchiveEntry>& entries) {
        uint64_t total = 0;

        for (const auto& entry : entries) {
            if (entry.IsFile()) {
                total++;
            }
        }

        return total;
    }

    uint64_t CountFolders(const std::vector<ArchiveEntry>& entries) {
        uint64_t total = 0;

        for (const auto& entry : entries) {
            if (entry.IsFolder()) {
                total++;
            }
        }

        return total;
    }

    uint32_t CountFiles32(const std::vector<ArchiveEntry>& entries) {
        uint64_t count = CountFiles(entries);

        if (count > std::numeric_limits<uint32_t>::max()) {
            return std::numeric_limits<uint32_t>::max();
        }

        return static_cast<uint32_t>(count);
    }

    std::string ActionName(HistoryAction action) {
        switch (action) {
        case HistoryAction::Create:
            return "Створення";
        case HistoryAction::Extract:
            return "Розпакування";
        case HistoryAction::Check:
            return "Перевірка";
        default:
            return "Невідомо";
        }
    }

    std::string FormatTime(int64_t timestamp) {
        std::time_t rawTime = static_cast<std::time_t>(timestamp);
        std::tm localTime = {};

#ifdef _WIN32
        localtime_s(&localTime, &rawTime);
#else
        localtime_r(&rawTime, &localTime);
#endif

        std::ostringstream stream;

        stream << std::put_time(&localTime, "%d.%m.%Y %H:%M");

        return stream.str();
    }
}

void ConsoleApp::Run() {
    bool work = true;

    while (work) {
        ShowMainMenu();

        int choice = ConsoleUtils::ReadInt("Ваш вибір", 0, 5, 0);

        switch (choice) {
        case 1:
            CreateArchive();
            break;
        case 2:
            ShowArchiveInfo();
            break;
        case 3:
            ExtractArchive();
            break;
        case 4:
            CheckArchive();
            break;
        case 5:
            ShowStatistics();
            break;
        case 0:
            work = false;
            break;
        default:
            break;
        }
    }
}

void ConsoleApp::ShowMainMenu() const {
    std::cout << "\n=== Архіватор SARC ===\n";
    std::cout << "1. Створити SARC архів\n";
    std::cout << "2. Показати інформацію про архів\n";
    std::cout << "3. Розпакувати архів\n";
    std::cout << "4. Перевірити архів\n";
    std::cout << "5. Статистика та історія\n";
    std::cout << "0. Вихід\n";
}

void ConsoleApp::CreateArchive() {
    std::cout << "\n--- Створення SARC архіву ---\n";

    std::string inputText = ConsoleUtils::ReadLine("Що архівувати: файли або папки через кому");
    auto inputPaths = ConsoleUtils::SplitPaths(inputText);

    if (inputPaths.empty()) {
        std::cout << "Нічого не вибрано.\n";
        return;
    }

    std::string outputFolder = ConsoleUtils::ReadLine("Папка для збереження архіву (порожньо = поточна папка)");

    if (outputFolder.empty()) {
        outputFolder = ".";
    }

    std::string archiveName = ConsoleUtils::ReadLine("Назва архіву, наприклад backup.sarc");

    if (archiveName.empty()) {
        std::cout << "Назва архіву порожня.\n";
        return;
    }

    archiveName = AddSarcExtension(archiveName);

    std::filesystem::path outputPath = std::filesystem::u8path(outputFolder);
    std::error_code fileError;

    std::filesystem::create_directories(outputPath, fileError);

    if (fileError) {
        std::cout << "Не вдалося створити папку для архіву.\n";
        return;
    }

    FileCollector collector;
    std::vector<FileItem> items = collector.CollectFiles(inputPaths);

    if (items.empty()) {
        std::cout << "Не знайдено файлів для архівації.\n";
        return;
    }

    std::filesystem::path archivePath = outputPath / std::filesystem::u8path(archiveName);
    SarcArchive archive;
    std::string error;
    bool success = archive.Create(items, archivePath.u8string(), &error);

    // статистика створення архіву
    appStatistics.AddCreate(archivePath.u8string(), success, CountFiles32(archive.Entries()), archive.TotalOriginalSize(), archive.TotalStoredSize());

    if (!success) {
        std::cout << "Помилка: " << error << "\n";
        return;
    }

    std::cout << "Архів створено: " << archivePath.u8string() << "\n";
}

void ConsoleApp::ShowArchiveInfo() {
    std::cout << "\n--- Інформація про архів ---\n";

    std::string archivePath = ConsoleUtils::ReadLine("Шлях до архіву");

    SarcArchive archive;

    if (OpenArchive(archivePath, archive)) {
        PrintArchiveInfo(archivePath, archive);
    }
}

void ConsoleApp::ExtractArchive() {
    std::cout << "\n--- Розпакування архіву ---\n";

    std::string archivePath = ConsoleUtils::ReadLine("Шлях до архіву");

    SarcArchive archive;

    if (!OpenArchive(archivePath, archive)) {
        appStatistics.AddExtract(archivePath, false, 0, 0, 0);
        return;
    }

    std::string outputDir = ConsoleUtils::ReadLine("Папка для розпакування");

    if (outputDir.empty()) {
        outputDir = "розпаковано";
    }

    std::string error;
    bool success = archive.Extract(outputDir, &error);

    appStatistics.AddExtract(archivePath, success, CountFiles32(archive.Entries()), archive.TotalOriginalSize(), archive.TotalStoredSize());

    if (!success) {
        std::cout << "Помилка: " << error << "\n";
        return;
    }

    std::cout << "Архів розпаковано у папку: " << outputDir << "\n";
}

void ConsoleApp::CheckArchive() {
    std::cout << "\n--- Перевірка архіву ---\n";

    std::string archivePath = ConsoleUtils::ReadLine("Шлях до архіву");

    SarcArchive archive;

    if (!OpenArchive(archivePath, archive)) {
        appStatistics.AddCheck(archivePath, false, 0, 0, 0);
        return;
    }

    std::string error;
    bool success = archive.Check(&error);

    appStatistics.AddCheck(archivePath, success, CountFiles32(archive.Entries()), archive.TotalOriginalSize(), archive.TotalStoredSize());

    if (!success) {
        std::cout << "Архів містить помилку: " << error << "\n";
        return;
    }

    std::cout << "Архів успішно перевірено.\n";
}

void ConsoleApp::ShowStatistics() const {
    const ProgramStats& stats = appStatistics.Stats();

    std::cout << "\n--- Статистика та історія ---\n";
    std::cout << "Шлях до бази: " << appStatistics.StoragePath() << "\n";
    std::cout << "Створено архівів: " << stats.archivesCreated << "\n";
    std::cout << "Розпаковано архівів: " << stats.archivesExtracted << "\n";
    std::cout << "Перевірено архівів: " << stats.archivesChecked << "\n";
    std::cout << "Оброблено початкових даних: " << ConsoleUtils::FormatSize(stats.totalSourceBytes) << "\n";
    std::cout << "Записано в архіви: " << ConsoleUtils::FormatSize(stats.totalArchiveBytes) << "\n";

    if (appStatistics.History().empty()) {
        std::cout << "\nІсторія поки порожня.\n";
        return;
    }

    std::cout << "\nОстанні операції:\n";

    for (const auto& record : appStatistics.History()) {
        std::cout << "  " << FormatTime(record.timestamp) << " | " << ActionName(record.action) << " | ";
        std::cout << (record.success ? "успішно" : "помилка") << "\n";
        std::cout << "    Архів: " << (record.archivePath.empty() ? "(не вказано)" : record.archivePath) << "\n";

        if (record.fileCount > 0 || record.originalSize > 0 || record.archiveSize > 0) {
            std::cout << "    Файлів: " << record.fileCount;
            std::cout << " | Початковий розмір: " << ConsoleUtils::FormatSize(record.originalSize);
            std::cout << " | В архіві: " << ConsoleUtils::FormatSize(record.archiveSize) << "\n";
        }
    }
}

bool ConsoleApp::OpenArchive(const std::string& archivePath, SarcArchive& archive) const {
    if (archivePath.empty()) {
        std::cout << "Шлях до архіву порожній.\n";
        return false;
    }

    if (!HasSarcExtension(archivePath)) {
        std::cout << "Підтримується тільки формат .sarc.\n";
        return false;
    }

    std::string error;

    if (!archive.Open(archivePath, &error)) {
        std::cout << "Помилка: " << error << "\n";
        return false;
    }

    return true;
}

void ConsoleApp::PrintArchiveInfo(const std::string& archivePath, const SarcArchive& archive) const {
    uint64_t original = archive.TotalOriginalSize();
    uint64_t stored = archive.TotalStoredSize();

    double ratio = original == 0 ? 0.0 : static_cast<double>(stored) * 100.0 / static_cast<double>(original);

    std::cout << "\nФайл: " << archivePath << "\n";
    std::cout << "Формат: SARC\n";
    std::cout << "Файлів: " << CountFiles(archive.Entries()) << "\n";
    std::cout << "Папок: " << CountFolders(archive.Entries()) << "\n";
    std::cout << "Початковий розмір: " << ConsoleUtils::FormatSize(original) << "\n";
    std::cout << "Розмір в архіві: " << ConsoleUtils::FormatSize(stored) << "\n";
    std::cout << "Відсоток від початкового розміру: " << std::fixed << std::setprecision(1) << ratio << "%\n";
    std::cout << "\nСписок елементів:\n";

    for (const auto& entry : archive.Entries()) {
        std::cout << (entry.IsFolder() ? "  [Папка] " : "  [Файл ] ");
        std::cout << entry.Path();

        if (entry.IsFile()) {
            std::cout << " | " << ConsoleUtils::FormatSize(entry.OriginalSize());

            if (entry.Compression() == ArchiveEntry::CompressionMethod::Rle) {
                std::cout << " | RLE";
            }
        }

        std::cout << "\n";
    }
}
