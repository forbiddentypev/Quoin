#include <PCH/PCH.h>
#include <Build/Compiler/CompilerMessage.h>

namespace Quoin
{
    namespace
    {
        bool ReadNumber(std::string_view Text, std::size_t& At, std::size_t& Value)
        {
            const std::size_t Start = At;
            Value = 0;
            while (At < Text.size() && Text[At] >= '0' && Text[At] <= '9' && At - Start < 9)
            {
                Value = Value * 10 + static_cast<std::size_t>(Text[At++] - '0');
            }
            return At > Start;
        }
    }

    std::optional<CompilerMessage> ParseCompilerMessage(std::string_view Line)
    {
        for (const std::string_view Marker : {"fatal error", "error", "warning"})
        {
            const std::size_t Found = Line.find(Marker);
            if (Found == std::string_view::npos || Found < 4 || Line.substr(Found - 2, 2) != ": ")
            {
                continue;
            }
            // Before the marker: "path:line:column" or "path(line,column)".
            std::string_view Where = Line.substr(0, Found - 2);
            const bool Msvc = Where.ends_with(')');
            const std::size_t Split = Msvc ? Where.rfind('(') : std::string_view::npos;
            CompilerMessage Message;
            std::size_t At = 0;
            if (Msvc && Split != std::string_view::npos)
            {
                At = Split + 1;
                if (!ReadNumber(Where, At, Message.Line))
                {
                    continue;
                }
                if (At < Where.size() && Where[At] == ',')
                {
                    ReadNumber(Where, ++At, Message.Column);
                }
                Message.File = std::string(Where.substr(0, Split));
            }
            else
            {
                const std::size_t Last = Where.rfind(':');
                if (Last == std::string_view::npos)
                {
                    continue;
                }
                const std::size_t Previous = Where.rfind(':', Last - 1);
                At = Previous + 1;
                if (Previous != std::string_view::npos && ReadNumber(Where, At, Message.Line) && At == Last)
                {
                    ReadNumber(Where, ++At, Message.Column);
                    Message.File = std::string(Where.substr(0, Previous));
                }
                else
                {
                    At = Last + 1;
                    if (!ReadNumber(Where, At, Message.Line) || At != Where.size())
                    {
                        continue;
                    }
                    Message.File = std::string(Where.substr(0, Last));
                }
            }
            Message.IsError = Marker != "warning";
            const std::size_t Colon = Line.find(':', Found + Marker.size());
            Message.Text = std::string(Line.substr(Colon == std::string_view::npos ? Found : Colon + 1));
            Message.Text.erase(0, Message.Text.find_first_not_of(' '));
            return Message;
        }
        return std::nullopt;
    }
}
