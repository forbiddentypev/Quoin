#include <PCH/PCH.h>
#include <Editor/TextEditor/TextEditor.h>
#include <Editor/TextEditor/Utf8.h>

namespace Quoin
{
    namespace
    {
        enum class CharacterClass
        {
            Space,
            Word,
            Punctuation
        };

        CharacterClass Classify(char Character) noexcept
        {
            const auto Byte = static_cast<unsigned char>(Character);
            if (Byte == ' ' || Byte == '\t' || Byte == '\r')
            {
                return CharacterClass::Space;
            }
            const bool IsWord = Byte >= 0x80 || Byte == '_' || (Byte >= '0' && Byte <= '9') ||
                                (Byte >= 'a' && Byte <= 'z') || (Byte >= 'A' && Byte <= 'Z');
            return IsWord ? CharacterClass::Word : CharacterClass::Punctuation;
        }

        TextPosition Advance(TextPosition Start, std::string_view Text) noexcept
        {
            for (const char Character : Text)
            {
                if (Character == '\n')
                {
                    ++Start.Line;
                    Start.Column = 0;
                }
                else
                {
                    ++Start.Column;
                }
            }
            return Start;
        }

        std::string NormalizeLineBreaks(std::string_view Text)
        {
            std::string Result;
            Result.reserve(Text.size());
            for (std::size_t Index = 0; Index < Text.size(); ++Index)
            {
                if (Text[Index] != '\r')
                {
                    Result += Text[Index];
                }
                else if (Index + 1 == Text.size() || Text[Index + 1] != '\n')
                {
                    Result += '\n';
                }
            }
            return Result;
        }
    }

    void TextEditor::Reset(std::string_view Text)
    {
        Buffer.SetText(Text);
        Cursor = Anchor = {};
        UndoStack.clear();
        RedoStack.clear();
        BaseRevision = ++LastRevision;
        DirtyLine = 0;
        CanMergeTyping = HasPreferredColumn = GroupHasStep = false;
        Notify();
    }

    void TextEditor::SetCursor(TextPosition Position, bool ExtendSelection)
    {
        Cursor = Buffer.Clamp(Position);
        if (!ExtendSelection)
        {
            Anchor = Cursor;
        }
        CanMergeTyping = HasPreferredColumn = false;
    }

    void TextEditor::Select(TextRange Range)
    {
        SetCursor(Range.Start);
        SetCursor(Range.End, true);
    }

    void TextEditor::SelectAll()
    {
        Select({{}, Buffer.GetEnd()});
    }

    TextPosition TextEditor::Target(TextPosition From, CursorMovement Movement) const
    {
        const std::string& Line = Buffer.GetLine(From.Line);
        const bool AtStart = From.Column == 0;
        const bool AtEnd = From.Column == Line.size();

        switch (Movement)
        {
        case CursorMovement::Left:
            if (!AtStart)
            {
                return {From.Line, Utf8::PreviousCharacter(Line, From.Column)};
            }
            return From.Line == 0 ? From : TextPosition{From.Line - 1, Buffer.GetLine(From.Line - 1).size()};
        case CursorMovement::Right:
            if (!AtEnd)
            {
                return {From.Line, Utf8::NextCharacter(Line, From.Column)};
            }
            return From.Line + 1 == Buffer.GetLineCount() ? From : TextPosition{From.Line + 1, 0};
        case CursorMovement::WordLeft:
        {
            if (AtStart)
            {
                return Target(From, CursorMovement::Left);
            }
            std::size_t Column = From.Column;
            while (Column > 0 && Classify(Line[Column - 1]) == CharacterClass::Space)
            {
                --Column;
            }
            if (Column > 0)
            {
                const CharacterClass Class = Classify(Line[Column - 1]);
                while (Column > 0 && Classify(Line[Column - 1]) == Class)
                {
                    --Column;
                }
            }
            return {From.Line, Utf8::SnapToBoundary(Line, Column)};
        }
        case CursorMovement::WordRight:
        {
            if (AtEnd)
            {
                return Target(From, CursorMovement::Right);
            }
            std::size_t Column = From.Column;
            while (Column < Line.size() && Classify(Line[Column]) == CharacterClass::Space)
            {
                ++Column;
            }
            if (Column < Line.size())
            {
                const CharacterClass Class = Classify(Line[Column]);
                while (Column < Line.size() && Classify(Line[Column]) == Class)
                {
                    ++Column;
                }
            }
            return {From.Line, Column};
        }
        case CursorMovement::Up:
            if (From.Line == 0)
            {
                return {0, 0};
            }
            return {From.Line - 1, Utf8::IndexOfVisualColumn(Buffer.GetLine(From.Line - 1), PreferredColumn, TabSize)};
        case CursorMovement::Down:
            if (From.Line + 1 == Buffer.GetLineCount())
            {
                return Buffer.GetEnd();
            }
            return {From.Line + 1, Utf8::IndexOfVisualColumn(Buffer.GetLine(From.Line + 1), PreferredColumn, TabSize)};
        case CursorMovement::LineStart:
            return {From.Line, 0};
        case CursorMovement::LineEnd:
            return {From.Line, Line.size()};
        case CursorMovement::DocumentStart:
            return {};
        case CursorMovement::DocumentEnd:
            return Buffer.GetEnd();
        }
        return From;
    }

    void TextEditor::Move(CursorMovement Movement, bool ExtendSelection)
    {
        const bool Vertical = Movement == CursorMovement::Up || Movement == CursorMovement::Down;
        if (Vertical && !HasPreferredColumn)
        {
            PreferredColumn = Utf8::VisualColumn(Buffer.GetLine(Cursor.Line), Cursor.Column, TabSize);
        }

        TextPosition Destination;
        // Left and Right collapse a selection to its edge.
        if (!ExtendSelection && HasSelection() && Movement == CursorMovement::Left)
        {
            Destination = GetSelection().Start;
        }
        else if (!ExtendSelection && HasSelection() && Movement == CursorMovement::Right)
        {
            Destination = GetSelection().End;
        }
        else
        {
            Destination = Target(Cursor, Movement);
        }

        SetCursor(Destination, ExtendSelection);
        HasPreferredColumn = Vertical;
    }

    void TextEditor::Apply(TextRange Range, std::string_view Text, bool Typing)
    {
        Range = Buffer.Normalize(Range);
        if (Range.IsEmpty() && Text.empty())
        {
            return;
        }

        Edit Change{Range.Start, Buffer.GetText(Range), std::string(Text)};
        const bool Joins = GroupDepth > 0 && GroupHasStep;
        bool Merges = false;
        if (!Joins && Typing && CanMergeTyping && !UndoStack.empty() && Change.Removed.empty())
        {
            const Edit& Previous = UndoStack.back().Edits.back();
            const bool StartsWord = Classify(Change.Inserted.front()) == CharacterClass::Space &&
                                    Classify(Previous.Inserted.back()) != CharacterClass::Space;
            Merges = Advance(Previous.Start, Previous.Inserted) == Change.Start && !StartsWord;
        }

        if (!Joins && !Merges)
        {
            UndoStack.push_back({{}, Cursor, Anchor, {}, 0});
        }

        Step& Current = UndoStack.back();
        DirtyLine = std::min(DirtyLine, Range.Start.Line);
        Cursor = Anchor = Buffer.Replace(Range, Text);
        if (Merges)
        {
            Current.Edits.back().Inserted += Change.Inserted;
        }
        else
        {
            Current.Edits.push_back(std::move(Change));
        }
        Current.CursorAfter = Cursor;
        Current.Revision = ++LastRevision;

        RedoStack.clear();
        GroupHasStep = GroupDepth > 0;
        CanMergeTyping = Typing;
        HasPreferredColumn = false;
        Trim();
        Notify();
    }

    void TextEditor::Insert(std::string_view Text)
    {
        const std::string Normalized = NormalizeLineBreaks(Text);
        const bool Typing = !HasSelection() && !Normalized.empty() && Normalized != "\n" &&
                            Utf8::NextBoundary(Normalized, 0) == Normalized.size();
        Apply(GetSelection(), Normalized, Typing);
    }

    void TextEditor::Backspace(bool WholeWord)
    {
        const TextRange Range = HasSelection()
            ? GetSelection()
            : TextRange{Target(Cursor, WholeWord ? CursorMovement::WordLeft : CursorMovement::Left), Cursor};
        Apply(Range, {}, false);
    }

    void TextEditor::DeleteForward(bool WholeWord)
    {
        const TextRange Range = HasSelection()
            ? GetSelection()
            : TextRange{Cursor, Target(Cursor, WholeWord ? CursorMovement::WordRight : CursorMovement::Right)};
        Apply(Range, {}, false);
    }

    void TextEditor::ReplaceRange(TextRange Range, std::string_view Text)
    {
        Apply(Range, NormalizeLineBreaks(Text), false);
    }

    void TextEditor::BeginGroup() noexcept
    {
        if (GroupDepth++ == 0)
        {
            GroupHasStep = CanMergeTyping = false;
        }
    }

    void TextEditor::EndGroup() noexcept
    {
        if (GroupDepth > 0 && --GroupDepth == 0)
        {
            GroupHasStep = CanMergeTyping = false;
        }
    }

    bool TextEditor::Undo()
    {
        if (UndoStack.empty() || GroupDepth > 0)
        {
            return false;
        }
        Step Current = std::move(UndoStack.back());
        UndoStack.pop_back();
        for (auto Change = Current.Edits.rbegin(); Change != Current.Edits.rend(); ++Change)
        {
            DirtyLine = std::min(DirtyLine, Change->Start.Line);
            Buffer.Replace({Change->Start, Advance(Change->Start, Change->Inserted)}, Change->Removed);
        }
        Cursor = Current.CursorBefore;
        Anchor = Current.AnchorBefore;
        RedoStack.push_back(std::move(Current));
        CanMergeTyping = HasPreferredColumn = false;
        Notify();
        return true;
    }

    bool TextEditor::Redo()
    {
        if (RedoStack.empty() || GroupDepth > 0)
        {
            return false;
        }
        Step Current = std::move(RedoStack.back());
        RedoStack.pop_back();
        for (const Edit& Change : Current.Edits)
        {
            DirtyLine = std::min(DirtyLine, Change.Start.Line);
            Buffer.Replace({Change.Start, Advance(Change.Start, Change.Removed)}, Change.Inserted);
        }
        Cursor = Anchor = Current.CursorAfter;
        UndoStack.push_back(std::move(Current));
        CanMergeTyping = HasPreferredColumn = false;
        Notify();
        return true;
    }

    void TextEditor::SetUndoLimit(std::size_t InLimit)
    {
        UndoLimit = std::max<std::size_t>(InLimit, 1);
        Trim();
    }

    void TextEditor::Trim()
    {
        if (UndoStack.size() > UndoLimit)
        {
            const std::size_t Excess = UndoStack.size() - UndoLimit;
            BaseRevision = UndoStack[Excess - 1].Revision;
            UndoStack.erase(UndoStack.begin(), UndoStack.begin() + static_cast<std::ptrdiff_t>(Excess));
        }
    }

    void TextEditor::Notify() const
    {
        if (Listener)
        {
            Listener();
        }
    }
}
