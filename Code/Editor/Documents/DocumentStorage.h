#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    // Persistence boundary for documents. Contents are raw bytes.
    class DocumentStorage
    {
    public:
        virtual ~DocumentStorage() = default;

        virtual std::optional<std::string> Load(const std::filesystem::path& Path) = 0;
        virtual bool Save(const std::filesystem::path& Path, std::string_view Contents) = 0;
    };
}
