#pragma once

#include <PCH/PCH.h>

// Code point boundaries in UTF-8 text. A byte that is not part of a valid
// sequence counts as one character, so malformed files stay editable.
namespace Quoin::Utf8
{
    std::size_t NextBoundary(std::string_view Text, std::size_t Index) noexcept;
    std::size_t PreviousBoundary(std::string_view Text, std::size_t Index) noexcept;

    // Moves an index inside a character back to the start of that character.
    std::size_t SnapToBoundary(std::string_view Text, std::size_t Index) noexcept;

    // The code point starting at Index; a malformed byte yields its own value.
    char32_t Decode(std::string_view Text, std::size_t Index) noexcept;

    // Boundaries of user-visible characters: a base with its combining marks,
    // emoji joined into one glyph, or a pair of flag letters. This covers the
    // common cases of Unicode segmentation, not every script rule.
    std::size_t NextCharacter(std::string_view Text, std::size_t Index) noexcept;
    std::size_t PreviousCharacter(std::string_view Text, std::size_t Index) noexcept;

    // Screen column of a byte offset, and the reverse, with tab stops.
    std::size_t VisualColumn(std::string_view Text, std::size_t Index, std::size_t TabSize) noexcept;
    std::size_t IndexOfVisualColumn(std::string_view Text, std::size_t Column, std::size_t TabSize) noexcept;

    // Lower-cases Latin, Greek and Cyrillic letters. The result has the same
    // byte length, so offsets stay valid.
    std::string FoldCase(std::string_view Text);

    // Number of characters before Index, and the reverse conversion.
    std::size_t CountCharacters(std::string_view Text, std::size_t Index) noexcept;
    std::size_t IndexOfCharacter(std::string_view Text, std::size_t Count) noexcept;
}
