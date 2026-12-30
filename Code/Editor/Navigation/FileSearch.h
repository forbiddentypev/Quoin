#pragma once

#include <PCH/PCH.h>

namespace Quoin::Navigation
{
    struct FileMatch
    {
        std::filesystem::path Path;
        // Zero-based line and byte column.
        std::size_t Line = 0;
        std::size_t Column = 0;
        std::string Preview;
    };

    // Searches the text files below Root. Hidden folders, build folders, binary
    // files and files over 2 MB are skipped. Stops after Limit matches.
    std::vector<FileMatch> SearchFiles(const std::filesystem::path& Root, std::string_view Query, bool CaseSensitive,
                                       std::size_t Limit = 500);
}
