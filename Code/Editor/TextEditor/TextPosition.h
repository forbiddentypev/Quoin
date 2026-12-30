#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    // Zero-based. Column is a byte offset into the UTF-8 line.
    struct TextPosition
    {
        std::size_t Line = 0;
        std::size_t Column = 0;

        auto operator<=>(const TextPosition&) const = default;
    };

    // Half-open: Start is included, End is not.
    struct TextRange
    {
        TextPosition Start;
        TextPosition End;

        bool IsEmpty() const noexcept { return Start == End; }
        bool operator==(const TextRange&) const = default;
    };
}
