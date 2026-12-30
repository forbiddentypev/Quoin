#pragma once

#include <PCH/PCH.h>
#include <Language/API/LanguageSupport.h>

namespace Quoin
{
    // Starts with C++, CMake and plain text.
    class LanguageRegistry
    {
    public:
        LanguageRegistry();

        // Fails for null or an already registered name.
        bool Register(std::shared_ptr<LanguageSupport> Support);
        // Falls back to plain text.
        const LanguageSupport& Find(const std::filesystem::path& Path) const;

    private:
        std::map<std::string, std::shared_ptr<LanguageSupport>, std::less<>> Languages;
    };
}
