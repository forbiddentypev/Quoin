#pragma once

#include <PCH/PCH.h>
#include <Editor/Documents/DocumentStorage.h>

namespace Quoin
{
    // Saves through a temporary file so a failed save keeps the old contents.
    // Symbolic links are followed and existing permissions are kept.
    class FileDocumentStorage : public DocumentStorage
    {
    public:
        std::optional<std::string> Load(const std::filesystem::path& Path) override;
        bool Save(const std::filesystem::path& Path, std::string_view Contents) override;
    };
}
