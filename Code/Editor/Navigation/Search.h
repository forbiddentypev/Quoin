#pragma once

#include <PCH/PCH.h>
#include <Editor/TextEditor/TextEditor.h>

// Literal text search. Case-insensitive matching folds Latin, Greek and
// Cyrillic letters.
// An empty query matches nothing. Queries may contain line breaks.
namespace Quoin::Navigation
{
    // First match starting at or after From, wrapping to the top.
    std::optional<TextRange> FindNext(const TextBuffer& Buffer, std::string_view Query, TextPosition From,
                                      bool CaseSensitive);
    // Last match starting before From, wrapping to the bottom.
    std::optional<TextRange> FindPrevious(const TextBuffer& Buffer, std::string_view Query, TextPosition From,
                                          bool CaseSensitive);

    // Selects the next match after the selection, or the previous one before it.
    bool SelectNext(TextEditor& Editor, std::string_view Query, bool CaseSensitive);
    bool SelectPrevious(TextEditor& Editor, std::string_view Query, bool CaseSensitive);

    // Replaces the selection if it is a match, then selects the next match.
    bool ReplaceAndFind(TextEditor& Editor, std::string_view Query, std::string_view Replacement, bool CaseSensitive);
    // Returns the number replaced. Undoes as one step.
    std::size_t ReplaceAll(TextEditor& Editor, std::string_view Query, std::string_view Replacement,
                           bool CaseSensitive);

    // One-based line number, clamped to the document.
    void GoToLine(TextEditor& Editor, std::size_t LineNumber);
}
