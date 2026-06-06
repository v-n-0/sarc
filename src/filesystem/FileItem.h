#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

class FileItem {
    public:
        enum class Type : uint8_t {
            File = 0,
            Folder = 1
        };

        FileItem() = default;
        FileItem(std::filesystem::path fullPath, std::string archivePath, Type type);

        static FileItem File(std::filesystem::path fullPath, std::string archivePath);
        static FileItem Folder(std::filesystem::path fullPath, std::string archivePath);

        const std::filesystem::path& FullPath() const;
        const std::string& ArchivePath() const;
        const std::string& Name() const;
        Type ItemType() const;
        bool IsFile() const;
        bool IsFolder() const;

    private:
        std::filesystem::path fullPath;
        std::string archivePath;
        std::string name;
        Type type = Type::File;
};
