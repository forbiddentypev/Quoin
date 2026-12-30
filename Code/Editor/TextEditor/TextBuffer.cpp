#include <PCH/PCH.h>
#include <Editor/TextEditor/TextBuffer.h>
#include <Editor/TextEditor/Utf8.h>

namespace Quoin
{
    namespace
    {
        std::vector<std::string> SplitLines(std::string_view Text)
        {
            std::vector<std::string> Result;
            std::size_t Start = 0;
            for (std::size_t Break = Text.find('\n'); Break != std::string_view::npos; Break = Text.find('\n', Start))
            {
                Result.emplace_back(Text.substr(Start, Break - Start));
                Start = Break + 1;
            }
            Result.emplace_back(Text.substr(Start));
            return Result;
        }
    }

    void TextBuffer::SetText(std::string_view Text)
    {
        Lines = SplitLines(Text);
    }

    std::string TextBuffer::GetText() const
    {
        return GetText({{}, GetEnd()});
    }

    std::string TextBuffer::GetText(TextRange Range) const
    {
        Range = Normalize(Range);
        if (Range.Start.Line == Range.End.Line)
        {
            return Lines[Range.Start.Line].substr(Range.Start.Column, Range.End.Column - Range.Start.Column);
        }

        std::string Result = Lines[Range.Start.Line].substr(Range.Start.Column);
        for (std::size_t Line = Range.Start.Line + 1; Line < Range.End.Line; ++Line)
        {
            Result += '\n';
            Result += Lines[Line];
        }
        Result += '\n';
        Result.append(Lines[Range.End.Line], 0, Range.End.Column);
        return Result;
    }

    TextPosition TextBuffer::Clamp(TextPosition Position) const noexcept
    {
        if (Position.Line >= Lines.size())
        {
            return GetEnd();
        }
        Position.Column = Utf8::SnapToBoundary(Lines[Position.Line], Position.Column);
        return Position;
    }

    TextRange TextBuffer::Normalize(TextRange Range) const noexcept
    {
        Range.Start = Clamp(Range.Start);
        Range.End = Clamp(Range.End);
        if (Range.End < Range.Start)
        {
            std::swap(Range.Start, Range.End);
        }
        return Range;
    }

    std::size_t TextBuffer::ToOffset(TextPosition Position) const noexcept
    {
        Position = Clamp(Position);
        std::size_t Offset = Position.Column;
        for (std::size_t Line = 0; Line < Position.Line; ++Line)
        {
            Offset += Lines[Line].size() + 1;
        }
        return Offset;
    }

    TextPosition TextBuffer::ToPosition(std::size_t Offset) const noexcept
    {
        for (std::size_t Line = 0; Line < Lines.size(); ++Line)
        {
            if (Offset <= Lines[Line].size())
            {
                return {Line, Offset};
            }
            Offset -= Lines[Line].size() + 1;
        }
        return GetEnd();
    }

    TextPosition TextBuffer::Replace(TextRange Range, std::string_view Text)
    {
        Range = Normalize(Range);
        std::vector<std::string> Inserted = SplitLines(Text);
        const TextPosition End{Range.Start.Line + Inserted.size() - 1,
                               (Inserted.size() == 1 ? Range.Start.Column : 0) + Inserted.back().size()};

        Inserted.front().insert(0, Lines[Range.Start.Line], 0, Range.Start.Column);
        Inserted.back().append(Lines[Range.End.Line], Range.End.Column);

        const auto First = Lines.begin() + static_cast<std::ptrdiff_t>(Range.Start.Line);
        const auto Last = Lines.begin() + static_cast<std::ptrdiff_t>(Range.End.Line) + 1;
        const auto At = Lines.erase(First, Last);
        Lines.insert(At, std::make_move_iterator(Inserted.begin()), std::make_move_iterator(Inserted.end()));
        return End;
    }
}
