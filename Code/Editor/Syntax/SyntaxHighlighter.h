#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    enum class TokenType
    {
        Text,
        Keyword,
        Identifier,
        Number,
        String,
        Comment,
        Operator,
        Type,
        Preprocessor
    };

    struct Token
    {
        std::size_t Start = 0;
        std::size_t Length = 0;
        TokenType Type = TokenType::Text;
    };

    class SyntaxHighlighter
    {
    public:
        virtual ~SyntaxHighlighter() = default;

        // Tokens in order, without overlap, as byte offsets into Line. State
        // carries multi-line constructs; it is 0 before the first line.
        virtual std::vector<Token> Highlight(std::string_view Line, int& State) const = 0;
    };

    class PlainTextHighlighter : public SyntaxHighlighter
    {
    public:
        std::vector<Token> Highlight(std::string_view Line, int&) const override
        {
            if (Line.empty())
            {
                return {};
            }
            return {{0, Line.size(), TokenType::Text}};
        }
    };
}
