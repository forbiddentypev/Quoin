#pragma once

#include <PCH/PCH.h>
#include <Editor/TextEditor/TextBuffer.h>

namespace Quoin
{
    enum class CursorMovement
    {
        Left,
        Right,
        WordLeft,
        WordRight,
        Up,
        Down,
        LineStart,
        LineEnd,
        DocumentStart,
        DocumentEnd
    };

    // One buffer with a cursor, a selection and undo history.
    // The selection runs between the anchor and the cursor.
    class TextEditor
    {
    public:
        // Called after every change to the text.
        void SetChangeListener(std::function<void()> InListener) { Listener = std::move(InListener); }

        // Tab stops used to keep the column during vertical movement.
        void SetTabSize(std::size_t InTabSize) noexcept { TabSize = std::max<std::size_t>(InTabSize, 1); }
        // Oldest undo steps are dropped beyond this many.
        void SetUndoLimit(std::size_t InLimit);

        // The first line changed since the last call, or npos if none.
        std::size_t TakeDirtyLine() noexcept { return std::exchange(DirtyLine, std::string::npos); }

        // Replaces the contents and discards cursor and history.
        void Reset(std::string_view Text);
        const TextBuffer& GetBuffer() const noexcept { return Buffer; }

        TextPosition GetCursor() const noexcept { return Cursor; }
        TextRange GetSelection() const noexcept { return Buffer.Normalize({Anchor, Cursor}); }
        bool HasSelection() const noexcept { return Anchor != Cursor; }
        std::string GetSelectedText() const { return Buffer.GetText(GetSelection()); }

        void SetCursor(TextPosition Position, bool ExtendSelection = false);
        // Places the anchor at Range.Start and the cursor at Range.End.
        void Select(TextRange Range);
        void SelectAll();
        void Move(CursorMovement Movement, bool ExtendSelection = false);

        // Typed or pasted text. CRLF and CR become line breaks. Replaces the
        // selection. Consecutive typing of single characters undoes as one step.
        void Insert(std::string_view Text);
        void Backspace(bool WholeWord = false);
        void DeleteForward(bool WholeWord = false);
        void ReplaceRange(TextRange Range, std::string_view Text);

        // Edits between these two calls undo and redo as one step. May nest.
        void BeginGroup() noexcept;
        void EndGroup() noexcept;
        // Stops later typing from joining the current undo step.
        void BreakUndoGroup() noexcept { CanMergeTyping = false; }

        bool CanUndo() const noexcept { return !UndoStack.empty(); }
        bool CanRedo() const noexcept { return !RedoStack.empty(); }
        bool Undo();
        bool Redo();

        // Identifies the current text state. Undo and redo restore earlier values.
        std::size_t GetRevision() const noexcept { return UndoStack.empty() ? BaseRevision : UndoStack.back().Revision; }

    private:
        struct Edit
        {
            TextPosition Start;
            std::string Removed;
            std::string Inserted;
        };

        struct Step
        {
            std::vector<Edit> Edits;
            TextPosition CursorBefore;
            TextPosition AnchorBefore;
            TextPosition CursorAfter;
            std::size_t Revision = 0;
        };

        void Apply(TextRange Range, std::string_view Text, bool Typing);
        TextPosition Target(TextPosition From, CursorMovement Movement) const;
        void Notify() const;
        void Trim();

        TextBuffer Buffer;
        TextPosition Cursor;
        TextPosition Anchor;
        std::vector<Step> UndoStack;
        std::vector<Step> RedoStack;
        std::function<void()> Listener;
        std::size_t LastRevision = 0;
        // Revision of the state below the oldest remaining undo step.
        std::size_t BaseRevision = 0;
        std::size_t UndoLimit = 10000;
        std::size_t TabSize = 4;
        std::size_t DirtyLine = 0;
        std::size_t PreferredColumn = 0;
        int GroupDepth = 0;
        bool GroupHasStep = false;
        bool CanMergeTyping = false;
        bool HasPreferredColumn = false;
    };
}
