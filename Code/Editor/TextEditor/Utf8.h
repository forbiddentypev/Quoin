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

    // Number of characters before Index, and the reverse conversion.
    std::size_t CountCharacters(std::string_view Text, std::size_t Index) noexcept;
    std::size_t IndexOfCharacter(std::string_view Text, std::size_t Count) noexcept;
}
