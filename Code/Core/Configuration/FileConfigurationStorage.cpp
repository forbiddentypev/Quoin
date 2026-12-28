#include <PCH/PCH.h>
#include <Core/Configuration/FileConfigurationStorage.h>

namespace Quoin
{
    FileConfigurationStorage::FileConfigurationStorage(std::filesystem::path InPath)
        : Path(std::move(InPath))
    {
    }

    bool FileConfigurationStorage::Load(ConfigurationStore& Store) const
    {
        std::error_code Error;
        if (!std::filesystem::is_regular_file(Path, Error))
        {
            return false;
        }

        std::ifstream Stream(Path);
        if (!Stream)
        {
            return false;
        }

        ConfigurationStore Loaded;
        std::string Line;
        bool FirstLine = true;
        while (std::getline(Stream, Line))
        {
            if (FirstLine && Line.starts_with("\xEF\xBB\xBF"))
            {
                Line.erase(0, 3);
            }
            FirstLine = false;

            if (!Line.empty() && Line.back() == '\r')
            {
                Line.pop_back();
            }
            if (Line.empty() || Line.front() == '#')
            {
                continue;
            }

            const std::size_t Separator = Line.find('=');
            const std::string_view View = Line;
            if (Separator == std::string::npos ||
                !Loaded.Set(View.substr(0, Separator), View.substr(Separator + 1)))
            {
                return false;
            }
        }

        if (Stream.bad())
        {
            return false;
        }

        Store = std::move(Loaded);
        return true;
    }

    bool FileConfigurationStorage::Save(const ConfigurationStore& Store) const
    {
        std::filesystem::path Temporary = Path;
        Temporary += ".tmp";

        std::error_code Error;
        {
            std::ofstream Stream(Temporary, std::ios::trunc);
            for (const auto& [Key, Value] : Store.GetAll())
            {
                Stream << Key << '=' << Value << '\n';
            }
            Stream.close();
            if (!Stream)
            {
                std::filesystem::remove(Temporary, Error);
                return false;
            }
        }

        std::filesystem::rename(Temporary, Path, Error);
        if (Error)
        {
            std::filesystem::remove(Temporary, Error);
            return false;
        }
        return true;
    }
}
