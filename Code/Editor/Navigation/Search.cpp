#include <PCH/PCH.h>
#include <Editor/Navigation/Search.h>

namespace Quoin::Navigation
{
    namespace
    {
        std::string Fold(std::string Text, bool CaseSensitive)
        {
            if (!CaseSensitive)
            {
                for (char& Character : Text)
                {
                    if (Character >= 'A' && Character <= 'Z')
                    {
                        Character = static_cast<char>(Character - 'A' + 'a');
                    }
                }
            }
            return Text;
        }

        TextRange ToRange(const TextBuffer& Buffer, std::size_t Offset, std::size_t Length)
        {
            return {Buffer.ToPosition(Offset), Buffer.ToPosition(Offset + Length)};
        }
    }

    std::optional<TextRange> FindNext(const TextBuffer& Buffer, std::string_view Query, TextPosition From,
                                      bool CaseSensitive)
    {
        if (Query.empty())
        {
            return std::nullopt;
        }
        const std::string Text = Fold(Buffer.GetText(), CaseSensitive);
        const std::string Wanted = Fold(std::string(Query), CaseSensitive);
        std::size_t Found = Text.find(Wanted, Buffer.ToOffset(From));
        if (Found == std::string::npos)
        {
            Found = Text.find(Wanted);
        }
        if (Found == std::string::npos)
        {
            return std::nullopt;
        }
        return ToRange(Buffer, Found, Wanted.size());
    }

    std::optional<TextRange> FindPrevious(const TextBuffer& Buffer, std::string_view Query, TextPosition From,
                                          bool CaseSensitive)
    {
        if (Query.empty())
        {
            return std::nullopt;
        }
        const std::string Text = Fold(Buffer.GetText(), CaseSensitive);
        const std::string Wanted = Fold(std::string(Query), CaseSensitive);
        const std::size_t Offset = Buffer.ToOffset(From);
        std::size_t Found = Offset == 0 ? std::string::npos : Text.rfind(Wanted, Offset - 1);
        if (Found == std::string::npos)
        {
            Found = Text.rfind(Wanted);
        }
        if (Found == std::string::npos)
        {
            return std::nullopt;
        }
        return ToRange(Buffer, Found, Wanted.size());
    }

    bool SelectNext(TextEditor& Editor, std::string_view Query, bool CaseSensitive)
    {
        const auto Match = FindNext(Editor.GetBuffer(), Query, Editor.GetSelection().End, CaseSensitive);
        if (Match)
        {
            Editor.Select(*Match);
        }
        return Match.has_value();
    }

    bool SelectPrevious(TextEditor& Editor, std::string_view Query, bool CaseSensitive)
    {
        const auto Match = FindPrevious(Editor.GetBuffer(), Query, Editor.GetSelection().Start, CaseSensitive);
        if (Match)
        {
            Editor.Select(*Match);
        }
        return Match.has_value();
    }

    bool ReplaceAndFind(TextEditor& Editor, std::string_view Query, std::string_view Replacement, bool CaseSensitive)
    {
        const bool Matches = !Query.empty() && Fold(Editor.GetSelectedText(), CaseSensitive) ==
                                                   Fold(std::string(Query), CaseSensitive);
        if (Matches)
        {
            Editor.ReplaceRange(Editor.GetSelection(), Replacement);
        }
        SelectNext(Editor, Query, CaseSensitive);
        return Matches;
    }

    std::size_t ReplaceAll(TextEditor& Editor, std::string_view Query, std::string_view Replacement,
                           bool CaseSensitive)
    {
        if (Query.empty())
        {
            return 0;
        }
        const std::string Text = Fold(Editor.GetBuffer().GetText(), CaseSensitive);
        const std::string Wanted = Fold(std::string(Query), CaseSensitive);
        std::vector<std::size_t> Matches;
        for (std::size_t Found = Text.find(Wanted); Found != std::string::npos;
             Found = Text.find(Wanted, Found + Wanted.size()))
        {
            Matches.push_back(Found);
        }

        // Back to front, so earlier offsets stay valid.
        Editor.BeginGroup();
        for (auto Offset = Matches.rbegin(); Offset != Matches.rend(); ++Offset)
        {
            Editor.ReplaceRange(ToRange(Editor.GetBuffer(), *Offset, Wanted.size()), Replacement);
        }
        Editor.EndGroup();
        return Matches.size();
    }

    void GoToLine(TextEditor& Editor, std::size_t LineNumber)
    {
        const std::size_t Line = std::clamp<std::size_t>(LineNumber, 1, Editor.GetBuffer().GetLineCount());
        Editor.SetCursor({Line - 1, 0});
    }
}
