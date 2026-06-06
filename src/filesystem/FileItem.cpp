#include "filesystem/FileItem.h"

#include <utility>

namespace {
    std::string ExtractName(const std::filesystem::path& fullPath, const std::string& archivePath) {
        if (!archivePath.empty()) {
            size_t position = archivePath.find_last_of("/\\");

            if (position == std::string::npos) {
                return archivePath;
            }

            return archivePath.substr(position + 1);
        }

        return fullPath.filename().generic_u8string();
    }
}

FileItem::FileItem(std::filesystem::path fullPathValue, std::string archivePathValue, Type typeValue)
    : fullPath(std::move(fullPathValue)),
      archivePath(std::move(archivePathValue)),
      name(ExtractName(fullPath, archivePath)),
      type(typeValue) {
}

FileItem FileItem::File(std::filesystem::path fullPath, std::string archivePath) {
    return FileItem(std::move(fullPath), std::move(archivePath), Type::File);
}

FileItem FileItem::Folder(std::filesystem::path fullPath, std::string archivePath) {
    return FileItem(std::move(fullPath), std::move(archivePath), Type::Folder);
}

const std::filesystem::path& FileItem::FullPath() const {
    return fullPath;
}

const std::string& FileItem::ArchivePath() const {
    return archivePath;
}

const std::string& FileItem::Name() const {
    return name;
}

FileItem::Type FileItem::ItemType() const {
    return type;
}

bool FileItem::IsFile() const {
    return type == Type::File;
}

bool FileItem::IsFolder() const {
    return type == Type::Folder;
}
