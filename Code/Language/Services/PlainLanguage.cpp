#include <PCH/PCH.h>
#include <Language/Services/BuiltinLanguages.h>

namespace Quoin
{
    namespace
    {
        class PlainLanguage : public LanguageSupport
        {
        public:
            std::string_view GetName() const noexcept override { return "Plain Text"; }

            std::vector<Token> Highlight(std::string_view Line, int& State) const override
            {
                return PlainTextHighlighter().Highlight(Line, State);
            }
        };
    }

    std::shared_ptr<LanguageSupport> CreatePlainLanguage()
    {
        return std::make_shared<PlainLanguage>();
    }
}
