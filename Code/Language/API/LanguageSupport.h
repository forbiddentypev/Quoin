#pragma once

#include <PCH/PCH.h>

#include <Editor/Editor.h>

namespace Quoin
{
    enum class SymbolKind
    {
        Type,
        Function
    };

    struct LanguageSymbol
    {
        std::string Name;
        SymbolKind Kind = SymbolKind::Function;
        TextPosition Position;
        // How many types enclose the symbol.
        std::size_t Depth = 0;
    };

    // What Quoin knows about one programming language.
    class LanguageSupport : public SyntaxHighlighter
    {
    public:
        virtual std::string_view GetName() const noexcept = 0;
        virtual std::vector<std::string_view> GetKeywords() const { return {}; }
        virtual std::vector<LanguageSymbol> FindSymbols(const TextBuffer&) const { return {}; }
        virtual std::vector<Diagnostic> Check(const TextBuffer&) const { return {}; }
    };
}
