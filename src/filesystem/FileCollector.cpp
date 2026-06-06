#include "filesystem/FileCollector.h"

#include <algorithm>

namespace fs = std::filesystem;

std::vector<FileItem> FileCollector::CollectFiles(const std::vector<fs::path>& inputs) const {
    std::vector<FileItem> items;
    std::vector<std::string> addedPaths;

    // для однієї вибраної папки зберігаємо тільки її вміст
    bool addOnlyFolderContent = false;

    if (inputs.size() == 1 && fs::exists(inputs[0]) && fs::is_directory(inputs[0])) {
        addOnlyFolderContent = true;
    }

    for (const fs::path& input : inputs) {
        if (!fs::exists(input)) {
            continue;
        }

        if (fs::is_regular_file(input)) {
            std::string archivePath = input.filename().generic_u8string();

            if (std::find(addedPaths.begin(), addedPaths.end(), archivePath) == addedPaths.end()) {
                items.push_back(FileItem::File(input, archivePath));
                addedPaths.push_back(archivePath);
            }

            continue;
        }

        if (!fs::is_directory(input)) {
            continue;
        }

        std::string folderName = input.filename().generic_u8string();

        if (folderName.empty()) {
            folderName = "root";
        }

        if (!addOnlyFolderContent) {
            if (std::find(addedPaths.begin(), addedPaths.end(), folderName) == addedPaths.end()) {
                items.push_back(FileItem::Folder(input, folderName));
                addedPaths.push_back(folderName);
            }
        }

        for (fs::directory_entry entry : fs::recursive_directory_iterator(input)) {
            fs::path relativePath = fs::relative(entry.path(), input);
            fs::path pathInArchive;

            if (addOnlyFolderContent) {
                pathInArchive = relativePath;
            } else {
                pathInArchive = fs::path(folderName) / relativePath;
            }

            std::string archivePath = pathInArchive.generic_u8string();

            if (archivePath.empty()) {
                continue;
            }

            if (std::find(addedPaths.begin(), addedPaths.end(), archivePath) != addedPaths.end()) {
                continue;
            }

            if (entry.is_directory()) {
                items.push_back(FileItem::Folder(entry.path(), archivePath));
            } else {
                items.push_back(FileItem::File(entry.path(), archivePath));
            }

            addedPaths.push_back(archivePath);
        }
    }

    return items;
}
