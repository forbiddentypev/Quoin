#pragma once

#include <PCH/PCH.h>
#include <Core/Configuration/ConfigurationStorage.h>

namespace Quoin
{
    // UTF-8 text file with one Key=Value per line. Blank lines and lines starting
    // with '#' are ignored on load and are not preserved by Save.
    class FileConfigurationStorage : public ConfigurationStorage
    {
    public:
        explicit FileConfigurationStorage(std::filesystem::path InPath);

        // Fails if the file is missing, unreadable or has a malformed line.
        bool Load(ConfigurationStore& Store) const override;
        // Writes a temporary file beside the target, then renames it over the
        // target. The parent directory must exist.
        bool Save(const ConfigurationStore& Store) const override;

    private:
        std::filesystem::path Path;
    };
}
