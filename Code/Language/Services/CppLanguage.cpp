#include <PCH/PCH.h>
#include <Language/Services/BuiltinLanguages.h>

namespace Quoin
{
    namespace
    {
        // Highlighter states. Values above InRawString index a raw string's
        // closing delimiter.
        constexpr int Normal = 0;
        constexpr int InComment = 1;
        constexpr int InRawString = 2;

        constexpr std::array<std::string_view, 80> Keywords{
            "alignas", "alignof", "auto", "bool", "break", "case", "catch", "char", "char8_t", "char16_t",
            "char32_t", "class", "co_await", "co_return", "co_yield", "concept", "const", "consteval",
            "constexpr", "constinit", "const_cast", "continue", "decltype", "default", "delete", "do", "double",
            "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false", "final", "float", "for",
            "friend", "goto", "if", "inline", "int", "long", "mutable", "namespace", "new", "noexcept",
            "nullptr", "operator", "override", "private", "protected", "public", "register", "reinterpret_cast",
            "requires", "return", "short", "signed", "sizeof", "static", "static_assert", "static_cast",
            "struct", "switch", "template", "this", "thread_local", "throw", "true", "try", "typedef", "typeid",
            "typename", "union", "unsigned", "using", "virtual", "void", "while"};

        bool IsWordStart(char Character) noexcept
        {
            const auto Byte = static_cast<unsigned char>(Character);
            return Byte >= 0x80 || Byte == '_' || (Byte >= 'a' && Byte <= 'z') || (Byte >= 'A' && Byte <= 'Z');
        }

        bool IsDigit(char Character) noexcept { return Character >= '0' && Character <= '9'; }
        bool IsWord(char Character) noexcept { return IsWordStart(Character) || IsDigit(Character); }

        bool IsDirective(std::string_view Line) noexcept
        {
            const std::size_t First = Line.find_first_not_of(" \t");
            return First != std::string_view::npos && Line[First] == '#';
        }

        class CppLanguage : public LanguageSupport
        {
        public:
            std::string_view GetName() const noexcept override { return "C++"; }

            std::vector<std::string_view> GetKeywords() const override
            {
                return {Keywords.begin(), Keywords.end()};
            }

            std::vector<Token> Highlight(std::string_view Line, int& State) const override
            {
                std::vector<Token> Tokens;
                std::size_t At = 0;
                const auto Add = [&](std::size_t End, TokenType Type)
                {
                    End = std::min(End, Line.size());
                    if (End > At)
                    {
                        Tokens.push_back({At, End - At, Type});
                    }
                    At = End;
                };

                if (State == InComment)
                {
                    const std::size_t Close = Line.find("*/");
                    State = Close == std::string_view::npos ? InComment : Normal;
                    Add(Close == std::string_view::npos ? Line.size() : Close + 2, TokenType::Comment);
                }
                else if (State >= InRawString)
                {
                    const std::string Closing = Delimiter(State);
                    const std::size_t Close = Line.find(Closing);
                    if (Close != std::string_view::npos)
                    {
                        State = Normal;
                    }
                    Add(Close == std::string_view::npos ? Line.size() : Close + Closing.size(), TokenType::String);
                }

                bool Include = false;
                while (At < Line.size())
                {
                    const char Character = Line[At];
                    const char Next = At + 1 < Line.size() ? Line[At + 1] : '\0';
                    if (Character == '/' && Next == '/')
                    {
                        Add(Line.size(), TokenType::Comment);
                    }
                    else if (Character == '/' && Next == '*')
                    {
                        const std::size_t Close = Line.find("*/", At + 2);
                        State = Close == std::string_view::npos ? InComment : Normal;
                        Add(Close == std::string_view::npos ? Line.size() : Close + 2, TokenType::Comment);
                    }
                    else if (Character == 'R' && Next == '"' && Line.find('(', At + 2) != std::string_view::npos)
                    {
                        const std::size_t Open = Line.find('(', At + 2);
                        const std::string Closing = ")" + std::string(Line.substr(At + 2, Open - At - 2)) + "\"";
                        const std::size_t Close = Line.find(Closing, Open + 1);
                        if (Close == std::string_view::npos)
                        {
                            State = Remember(Closing);
                        }
                        Add(Close == std::string_view::npos ? Line.size() : Close + Closing.size(), TokenType::String);
                    }
                    else if (Character == '"' || Character == '\'' || (Include && Character == '<'))
                    {
                        const char Terminator = Character == '<' ? '>' : Character;
                        std::size_t End = At + 1;
                        while (End < Line.size() && Line[End] != Terminator)
                        {
                            End += Line[End] == '\\' ? 2 : 1;
                        }
                        Add(End + 1, TokenType::String);
                    }
                    else if (Character == '#' && Line.find_first_not_of(" \t") == At)
                    {
                        std::size_t End = Line.find_first_not_of(" \t", At + 1);
                        while (End < Line.size() && IsWord(Line[End]))
                        {
                            ++End;
                        }
                        Include = Line.substr(At, End - At).ends_with("include");
                        Add(End == std::string_view::npos ? Line.size() : End, TokenType::Preprocessor);
                    }
                    else if (IsDigit(Character))
                    {
                        std::size_t End = At + 1;
                        while (End < Line.size() && (IsWord(Line[End]) || Line[End] == '.' || Line[End] == '\''))
                        {
                            ++End;
                        }
                        Add(End, TokenType::Number);
                    }
                    else if (IsWordStart(Character))
                    {
                        std::size_t End = At + 1;
                        while (End < Line.size() && IsWord(Line[End]))
                        {
                            ++End;
                        }
                        const std::string_view Word = Line.substr(At, End - At);
                        const bool Reserved = std::find(Keywords.begin(), Keywords.end(), Word) != Keywords.end();
                        Add(End, Reserved ? TokenType::Keyword : TokenType::Identifier);
                    }
                    else if (Character == ' ' || Character == '\t')
                    {
                        Add(At + 1, TokenType::Text);
                    }
                    else
                    {
                        Add(At + 1, TokenType::Operator);
                    }
                }
                return Tokens;
            }

            std::vector<Diagnostic> Check(const TextBuffer& Buffer) const override
            {
                std::vector<Diagnostic> Result;
                std::vector<std::pair<char, TextPosition>> Open;
                const auto Report = [&](TextPosition At, std::string Message)
                {
                    Result.push_back({DiagnosticSeverity::Error, {At, {At.Line, At.Column + 1}}, std::move(Message)});
                };
                int State = Normal;
                int Conditional = 0;
                for (std::size_t Number = 0; Number < Buffer.GetLineCount(); ++Number)
                {
                    const std::string& Line = Buffer.GetLine(Number);
                    const std::vector<Token> Tokens = Highlight(Line, State);
                    // Brackets may be unbalanced inside preprocessor branches.
                    const std::size_t First = Line.find_first_not_of(" \t");
                    if (First != std::string::npos && Line[First] == '#')
                    {
                        const std::string_view Directive = std::string_view(Line).substr(First);
                        Conditional += Directive.starts_with("#if") ? 1 : Directive.starts_with("#endif") ? -1 : 0;
                        continue;
                    }
                    if (Conditional > 0)
                    {
                        continue;
                    }
                    for (const Token& Part : Tokens)
                    {
                        if (Part.Type != TokenType::Operator)
                        {
                            continue;
                        }
                        const char Character = Line[Part.Start];
                        const TextPosition At{Number, Part.Start};
                        if (Character == '(' || Character == '[' || Character == '{')
                        {
                            Open.emplace_back(Character, At);
                        }
                        else if (Character == ')' || Character == ']' || Character == '}')
                        {
                            const char Wanted = Character == ')' ? '(' : Character == ']' ? '[' : '{';
                            if (Open.empty() || Open.back().first != Wanted)
                            {
                                Report(At, std::string("Unmatched '") + Character + "'");
                                return Result;
                            }
                            Open.pop_back();
                        }
                    }
                }
                for (const auto& [Character, At] : Open)
                {
                    Report(At, std::string("'") + Character + "' is never closed");
                }
                return Result;
            }

            // Reads statements outside function bodies. A heuristic: unusual
            // declarations may be missed.
            std::vector<LanguageSymbol> FindSymbols(const TextBuffer& Buffer) const override
            {
                enum class Scope { Namespace, Type, Other };
                std::vector<Scope> Scopes;
                std::vector<LanguageSymbol> Symbols;
                std::string Statement;
                std::vector<TextPosition> Positions;
                std::size_t Parentheses = 0;
                int State = Normal;

                const auto Clear = [&]
                {
                    Statement.clear();
                    Positions.clear();
                };
                const auto WordAt = [&](std::size_t End)
                {
                    while (End > 0 && Statement[End - 1] == ' ')
                    {
                        --End;
                    }
                    std::size_t Start = End;
                    while (Start > 0 && (IsWord(Statement[Start - 1]) || Statement[Start - 1] == ':' ||
                                         Statement[Start - 1] == '~'))
                    {
                        --Start;
                    }
                    return std::pair{Start, End};
                };
                const auto Analyze = [&](bool Body) -> Scope
                {
                    const std::size_t Depth = static_cast<std::size_t>(
                        std::count(Scopes.begin(), Scopes.end(), Scope::Type));
                    const std::size_t Paren = Statement.find('(');
                    const std::string Padded = " " + Statement;
                    if (Padded.find(" namespace ") != std::string::npos)
                    {
                        return Scope::Namespace;
                    }
                    for (const std::string_view Kind : {" class ", " struct ", " enum "})
                    {
                        std::size_t Found = Padded.rfind(Kind);
                        if (Found == std::string::npos || Paren != std::string::npos || !Body)
                        {
                            continue;
                        }
                        std::size_t Start = Found + Kind.size() - 1;
                        if (Statement.compare(Start, 6, "class ") == 0)
                        {
                            Start += 6;
                        }
                        std::size_t End = Start;
                        while (End < Statement.size() && IsWord(Statement[End]))
                        {
                            ++End;
                        }
                        if (End > Start)
                        {
                            Symbols.push_back({Statement.substr(Start, End - Start), SymbolKind::Type,
                                               Positions[Start], Depth});
                        }
                        return Scope::Type;
                    }
                    const bool InType = !Scopes.empty() && Scopes.back() == Scope::Type;
                    if (Paren == std::string::npos || (!Body && !InType))
                    {
                        return Scope::Other;
                    }
                    const auto [Start, End] = WordAt(Paren);
                    const std::string Name = Statement.substr(Start, End - Start);
                    const bool Assigned = Statement.find('=') < Paren;
                    if (Name.empty() || Assigned || Name == "if" || Name == "for" || Name == "while" ||
                        Name == "switch" || Name == "catch")
                    {
                        return Scope::Other;
                    }
                    const std::size_t Close = Statement.rfind(')', Statement.find(" : ", Paren));
                    const std::size_t Length = Close == std::string::npos || Close < Paren ? 1 : Close - Paren + 1;
                    std::string Arguments = Statement.substr(Paren, Length);
                    Symbols.push_back({Name + Arguments, SymbolKind::Function, Positions[Start], Depth});
                    return Scope::Other;
                };

                for (std::size_t Number = 0; Number < Buffer.GetLineCount(); ++Number)
                {
                    const std::string& Line = Buffer.GetLine(Number);
                    for (const Token& Part : Highlight(Line, State))
                    {
                        if (Part.Type == TokenType::Comment || IsDirective(Line))
                        {
                            continue;
                        }
                        const bool InFunction = std::find(Scopes.begin(), Scopes.end(), Scope::Other) != Scopes.end();
                        const char Character = Line[Part.Start];
                        if (Part.Type == TokenType::Operator && Character == '{')
                        {
                            Scopes.push_back(InFunction ? Scope::Other : Analyze(true));
                            Clear();
                            Parentheses = 0;
                        }
                        else if (Part.Type == TokenType::Operator && Character == '}')
                        {
                            if (!Scopes.empty())
                            {
                                Scopes.pop_back();
                            }
                            Clear();
                        }
                        else if (Part.Type == TokenType::Operator && Character == ';' && Parentheses == 0)
                        {
                            if (!InFunction)
                            {
                                Analyze(false);
                            }
                            Clear();
                        }
                        else if (!InFunction)
                        {
                            Parentheses += Character == '(' ? 1 : 0;
                            Parentheses -= Character == ')' && Parentheses > 0 ? 1 : 0;
                            const bool Label = Character == ':' && (Statement == "public" || Statement == "private" ||
                                                                    Statement == "protected");
                            if (Label)
                            {
                                Clear();
                                continue;
                            }
                            const bool Space = Part.Type == TokenType::Text;
                            if (Space && (Statement.empty() || Statement.back() == ' '))
                            {
                                continue;
                            }
                            for (std::size_t Offset = 0; Offset < Part.Length; ++Offset)
                            {
                                Statement += Space ? ' ' : Line[Part.Start + Offset];
                                Positions.push_back({Number, Part.Start + Offset});
                                if (Space)
                                {
                                    break;
                                }
                            }
                        }
                    }
                    if (!Statement.empty() && Statement.back() != ' ')
                    {
                        Statement += ' ';
                        Positions.push_back({Number, Line.size()});
                    }
                }
                return Symbols;
            }

        private:
            int Remember(const std::string& Closing) const
            {
                const auto Found = std::find(Delimiters.begin(), Delimiters.end(), Closing);
                const auto Index = static_cast<int>(Found - Delimiters.begin());
                if (Found == Delimiters.end())
                {
                    Delimiters.push_back(Closing);
                }
                return InRawString + Index;
            }

            std::string Delimiter(int State) const { return Delimiters.at(static_cast<std::size_t>(State - InRawString)); }

            mutable std::vector<std::string> Delimiters;
        };
    }

    std::shared_ptr<LanguageSupport> CreateCppLanguage()
    {
        return std::make_shared<CppLanguage>();
    }
}
