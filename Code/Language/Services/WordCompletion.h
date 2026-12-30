#pragma once

#include <PCH/PCH.h>
#include <Language/API/LanguageSupport.h>

namespace Quoin
{
    // Offers words already in the buffer, and the language's keywords, that
    // start with the word before the cursor. The language must outlive this.
    class WordCompletionProvider : public CompletionProvider
    {
    public:
        explicit WordCompletionProvider(const LanguageSupport& InLanguage) : Language(InLanguage) {}

        std::vector<CompletionItem> Complete(const TextBuffer& Buffer, TextPosition Position) override;

    private:
        const LanguageSupport& Language;
    };
}
