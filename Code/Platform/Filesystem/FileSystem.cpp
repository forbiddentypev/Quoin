#include <PCH/PCH.h>
#include <Platform/Filesystem/FileSystem.h>

namespace Quoin
{
    std::vector<DirectoryEntry> ListDirectory(const std::filesystem::path& Directory)
    {
        std::vector<DirectoryEntry> Entries;
        std::error_code Error;
        std::filesystem::directory_iterator Entry(
            Directory, std::filesystem::directory_options::skip_permission_denied, Error);
        for (; !Error && Entry != std::filesystem::directory_iterator(); Entry.increment(Error))
        {
            std::error_code Ignored;
            Entries.push_back({Entry->path(), Entry->is_directory(Ignored)});
        }
        std::sort(Entries.begin(), Entries.end(), [](const DirectoryEntry& Left, const DirectoryEntry& Right)
        {
            if (Left.IsDirectory != Right.IsDirectory)
            {
                return Left.IsDirectory;
            }
            return Left.Path.filename() < Right.Path.filename();
        });
        return Entries;
    }

    std::optional<FileDetails> GetFileDetails(const std::filesystem::path& Path)
    {
        std::error_code Error;
        const std::uintmax_t Size = std::filesystem::file_size(Path, Error);
        if (Error)
        {
            return std::nullopt;
        }
        const auto Written = std::filesystem::last_write_time(Path, Error);
        if (Error)
        {
            return std::nullopt;
        }
        const auto SystemTime = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
            Written - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now());
        const std::time_t Seconds = std::chrono::system_clock::to_time_t(SystemTime);
        std::array<char, 32> Text{};
        if (const std::tm* Local = std::localtime(&Seconds))
        {
            std::strftime(Text.data(), Text.size(), "%Y-%m-%d %H:%M", Local);
        }
        return FileDetails{Size, Text.data()};
    }
}
