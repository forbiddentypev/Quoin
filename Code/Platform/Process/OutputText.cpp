#include <PCH/PCH.h>
#include <Platform/Process/Process.h>

namespace Quoin
{
    void OutputText::Clear()
    {
        Lines.assign(1, "");
        Column = 0;
    }

    void OutputText::Append(std::string_view Bytes)
    {
        for (const char Character : Bytes)
        {
            switch (Current)
            {
            case State::Escape:
                Current = Character == '[' ? State::Control
                          : Character == ']' ? State::Command
                          : Character == '(' || Character == ')' ? State::Skip
                                                                 : State::Text;
                continue;
            case State::Control:
                if (Character >= 0x40 && Character <= 0x7E)
                {
                    // Erase to the end of the line.
                    if (Character == 'K')
                    {
                        Lines.back().resize(std::min(Column, Lines.back().size()));
                    }
                    Current = State::Text;
                }
                continue;
            case State::Command:
                Current = Character == '\a' ? State::Text : Character == '\x1b' ? State::CommandEscape : State::Command;
                continue;
            case State::CommandEscape:
            case State::Skip:
                Current = State::Text;
                continue;
            case State::Text:
                break;
            }

            if (Character == '\x1b')
            {
                Current = State::Escape;
            }
            else if (Character == '\n')
            {
                Lines.emplace_back();
                Column = 0;
                if (Lines.size() > 2000)
                {
                    Lines.erase(Lines.begin(), Lines.begin() + 500);
                }
            }
            else if (Character == '\r')
            {
                Column = 0;
            }
            else if (Character == '\b')
            {
                Column -= Column > 0 ? 1 : 0;
            }
            else if (static_cast<unsigned char>(Character) >= 0x20 || Character == '\t')
            {
                std::string& Line = Lines.back();
                if (Column < Line.size())
                {
                    Line[Column] = Character;
                }
                else if (Line.size() < 4000)
                {
                    Line += Character;
                }
                ++Column;
            }
        }
    }

    std::string QuoteForShell(std::string_view Text)
    {
        std::string Result = "'";
        for (const char Character : Text)
        {
            if (Character == '\'')
            {
                Result += "'\\''";
            }
            else
            {
                Result += Character;
            }
        }
        return Result + "'";
    }
}
