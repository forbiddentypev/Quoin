#include <PCH/PCH.h>
#include <Language/Detection/LanguageDetection.h>
#include <Language/Registry/LanguageRegistry.h>
#include <Language/Services/BuiltinLanguages.h>

namespace Quoin
{
    LanguageRegistry::LanguageRegistry()
    {
        Register(CreatePlainLanguage());
        Register(CreateCppLanguage());
        Register(CreateCMakeLanguage());
    }

    bool LanguageRegistry::Register(std::shared_ptr<LanguageSupport> Support)
    {
        if (!Support)
        {
            return false;
        }
        std::string Name(Support->GetName());
        return Languages.try_emplace(std::move(Name), std::move(Support)).second;
    }

    const LanguageSupport& LanguageRegistry::Find(const std::filesystem::path& Path) const
    {
        const auto Found = Languages.find(DetectLanguage(Path));
        return Found == Languages.end() ? *Languages.at("Plain Text") : *Found->second;
    }
}
