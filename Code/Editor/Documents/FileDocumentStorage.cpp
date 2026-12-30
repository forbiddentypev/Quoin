#include <PCH/PCH.h>
#include <Editor/Documents/FileDocumentStorage.h>

namespace Quoin
{
    std::optional<std::string> FileDocumentStorage::Load(const std::filesystem::path& Path)
    {
        std::error_code Error;
        if (!std::filesystem::is_regular_file(Path, Error))
        {
            return std::nullopt;
        }
        std::ifstream Stream(Path, std::ios::binary);
        if (!Stream)
        {
            return std::nullopt;
        }
        std::string Contents{std::istreambuf_iterator<char>(Stream), std::istreambuf_iterator<char>()};
        if (Stream.bad())
        {
            return std::nullopt;
        }
        return Contents;
    }

    bool FileDocumentStorage::Save(const std::filesystem::path& Path, std::string_view Contents)
    {
        std::error_code Error;
        std::filesystem::path Destination = Path;
        if (std::filesystem::is_symlink(Path, Error))
        {
            Destination = std::filesystem::canonical(Path, Error);
            if (Error)
            {
                return false;
            }
        }

        const std::filesystem::file_status Status = std::filesystem::status(Destination, Error);
        const bool Exists = std::filesystem::exists(Status);
        if (Exists && (!std::filesystem::is_regular_file(Status) ||
                       (Status.permissions() & std::filesystem::perms::owner_write) == std::filesystem::perms::none))
        {
            return false;
        }

        std::filesystem::path Temporary;
        for (int Attempt = 0; Temporary.empty() && Attempt < 100; ++Attempt)
        {
            std::filesystem::path Candidate = Destination;
            Candidate += ".quoin" + std::to_string(Attempt) + ".tmp";
            if (!std::filesystem::exists(std::filesystem::symlink_status(Candidate, Error)))
            {
                Temporary = std::move(Candidate);
            }
        }
        if (Temporary.empty())
        {
            return false;
        }

        {
            std::ofstream Stream(Temporary, std::ios::binary | std::ios::trunc);
            Stream.write(Contents.data(), static_cast<std::streamsize>(Contents.size()));
            Stream.close();
            if (!Stream)
            {
                std::filesystem::remove(Temporary, Error);
                return false;
            }
        }

        if (Exists)
        {
            std::filesystem::permissions(Temporary, Status.permissions(), Error);
            if (Error)
            {
                std::filesystem::remove(Temporary, Error);
                return false;
            }
        }
        std::filesystem::rename(Temporary, Destination, Error);
        if (Error)
        {
            std::filesystem::remove(Temporary, Error);
            return false;
        }
        return true;
    }
}
