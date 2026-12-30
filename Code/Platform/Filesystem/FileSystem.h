#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    struct DirectoryEntry
    {
        std::filesystem::path Path;
        bool IsDirectory = false;
    };

    // Folders first, then files, each sorted by name. Unreadable folders are empty.
    std::vector<DirectoryEntry> ListDirectory(const std::filesystem::path& Directory);

    struct FileDetails
    {
        std::uintmax_t Size = 0;
        // Local time as "YYYY-MM-DD HH:MM".
        std::string Modified;
    };

    std::optional<FileDetails> GetFileDetails(const std::filesystem::path& Path);
}
