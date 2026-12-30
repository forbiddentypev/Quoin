#include <PCH/PCH.h>
#include <Language/Services/BuiltinLanguages.h>

namespace Quoin
{
    namespace
    {
        constexpr std::array<std::string_view, 18> Commands{
            "add_executable", "add_library", "add_subdirectory", "add_test", "cmake_minimum_required",
            "else", "endif", "endforeach", "find_package", "foreach", "if", "message", "option", "project", "set",
            "target_compile_definitions", "target_include_directories", "target_link_libraries"};

        // State 1 is inside a bracket comment.
        class CMakeLanguage : public LanguageSupport
        {
        public:
            std::string_view GetName() const noexcept override { return "CMake"; }

            std::vector<std::string_view> GetKeywords() const override
            {
                return {Commands.begin(), Commands.end()};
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
                const auto CloseBracket = [&](std::size_t From)
                {
                    const std::size_t Close = Line.find("]]", From);
                    State = Close == std::string_view::npos ? 1 : 0;
                    Add(Close == std::string_view::npos ? Line.size() : Close + 2, TokenType::Comment);
                };
                if (State == 1)
                {
                    CloseBracket(0);
                }
                while (At < Line.size())
                {
                    const char Character = Line[At];
                    if (Line.substr(At).starts_with("#[["))
                    {
                        CloseBracket(At + 3);
                    }
                    else if (Character == '#')
                    {
                        Add(Line.size(), TokenType::Comment);
                    }
                    else if (Character == '"')
                    {
                        std::size_t End = At + 1;
                        while (End < Line.size() && Line[End] != '"')
                        {
                            End += Line[End] == '\\' ? 2 : 1;
                        }
                        Add(End + 1, TokenType::String);
                    }
                    else
                    {
                        std::size_t End = At;
                        while (End < Line.size() && Line[End] != ' ' && Line[End] != '(' && Line[End] != ')' &&
                               Line[End] != '"' && Line[End] != '#')
                        {
                            ++End;
                        }
                        if (End == At)
                        {
                            Add(At + 1, TokenType::Operator);
                            continue;
                        }
                        const std::size_t After = Line.find_first_not_of(' ', End);
                        const bool Command = After != std::string_view::npos && Line[After] == '(';
                        Add(End, Command ? TokenType::Keyword : TokenType::Identifier);
                    }
                }
                return Tokens;
            }
        };
    }

    std::shared_ptr<LanguageSupport> CreateCMakeLanguage()
    {
        return std::make_shared<CMakeLanguage>();
    }
}
