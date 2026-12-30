#pragma once

#include <PCH/PCH.h>
#include <Editor/TextEditor/TextPosition.h>

namespace Quoin
{
    // Lines of text without their '\n'. Always holds at least one line.
    // Stores bytes as given: line ending conversion belongs to the caller.
    class TextBuffer
    {
    public:
        TextBuffer() : Lines(1) {}
        explicit TextBuffer(std::string_view Text) : Lines(1) { SetText(Text); }

        void SetText(std::string_view Text);
        std::string GetText() const;
        std::string GetText(TextRange Range) const;

        std::size_t GetLineCount() const noexcept { return Lines.size(); }
        const std::string& GetLine(std::size_t Line) const { return Lines.at(Line); }
        TextPosition GetEnd() const noexcept { return {Lines.size() - 1, Lines.back().size()}; }

        // Nearest valid position that is not inside a character.
        TextPosition Clamp(TextPosition Position) const noexcept;
        // Clamped, with Start not after End.
        TextRange Normalize(TextRange Range) const noexcept;

        // Byte offset into GetText(), and the reverse conversion.
        std::size_t ToOffset(TextPosition Position) const noexcept;
        TextPosition ToPosition(std::size_t Offset) const noexcept;

        // Returns the position just after the inserted text.
        TextPosition Replace(TextRange Range, std::string_view Text);

    private:
        std::vector<std::string> Lines;
    };
}
