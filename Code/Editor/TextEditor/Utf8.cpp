#include <PCH/PCH.h>
#include <Editor/TextEditor/Utf8.h>

namespace Quoin::Utf8
{
    namespace
    {
        // Length of the valid sequence starting at Index, or 1 if there is none.
        std::size_t SequenceLength(std::string_view Text, std::size_t Index) noexcept
        {
            const auto Byte = [&](std::size_t At) { return static_cast<unsigned char>(Text[At]); };
            const unsigned char Lead = Byte(Index);
            std::size_t Length = 1;
            unsigned char Minimum = 0x80;
            unsigned char Maximum = 0xBF;

            if (Lead >= 0xC2 && Lead <= 0xDF)
            {
                Length = 2;
            }
            else if (Lead >= 0xE0 && Lead <= 0xEF)
            {
                Length = 3;
                Minimum = Lead == 0xE0 ? 0xA0 : 0x80;
                Maximum = Lead == 0xED ? 0x9F : 0xBF;
            }
            else if (Lead >= 0xF0 && Lead <= 0xF4)
            {
                Length = 4;
                Minimum = Lead == 0xF0 ? 0x90 : 0x80;
                Maximum = Lead == 0xF4 ? 0x8F : 0xBF;
            }

            if (Length == 1 || Text.size() - Index < Length || Byte(Index + 1) < Minimum || Byte(Index + 1) > Maximum)
            {
                return 1;
            }
            for (std::size_t Offset = 2; Offset < Length; ++Offset)
            {
                if ((Byte(Index + Offset) & 0xC0) != 0x80)
                {
                    return 1;
                }
            }
            return Length;
        }
    }

    std::size_t NextBoundary(std::string_view Text, std::size_t Index) noexcept
    {
        return Index >= Text.size() ? Text.size() : Index + SequenceLength(Text, Index);
    }

    std::size_t SnapToBoundary(std::string_view Text, std::size_t Index) noexcept
    {
        if (Index >= Text.size())
        {
            return Text.size();
        }
        for (std::size_t Back = 1; Back <= 3 && Back <= Index; ++Back)
        {
            if (SequenceLength(Text, Index - Back) > Back)
            {
                return Index - Back;
            }
        }
        return Index;
    }

    std::size_t PreviousBoundary(std::string_view Text, std::size_t Index) noexcept
    {
        Index = std::min(Index, Text.size());
        return Index == 0 ? 0 : SnapToBoundary(Text, Index - 1);
    }

    std::size_t CountCharacters(std::string_view Text, std::size_t Index) noexcept
    {
        std::size_t Count = 0;
        for (std::size_t At = 0; At < Index && At < Text.size(); At = NextBoundary(Text, At))
        {
            ++Count;
        }
        return Count;
    }

    std::size_t IndexOfCharacter(std::string_view Text, std::size_t Count) noexcept
    {
        std::size_t At = 0;
        for (; Count > 0 && At < Text.size(); --Count)
        {
            At = NextBoundary(Text, At);
        }
        return At;
    }

    char32_t Decode(std::string_view Text, std::size_t Index) noexcept
    {
        if (Index >= Text.size())
        {
            return 0;
        }
        const std::size_t Length = SequenceLength(Text, Index);
        const auto Lead = static_cast<unsigned char>(Text[Index]);
        if (Length == 1)
        {
            return Lead;
        }
        char32_t Code = Lead & (0x7F >> Length);
        for (std::size_t Offset = 1; Offset < Length; ++Offset)
        {
            Code = (Code << 6) | (static_cast<unsigned char>(Text[Index + Offset]) & 0x3F);
        }
        return Code;
    }

    namespace
    {
        constexpr char32_t ZeroWidthJoiner = 0x200D;

        bool Extends(char32_t Code) noexcept
        {
            constexpr std::array<std::pair<char32_t, char32_t>, 19> Ranges{{
                {0x0300, 0x036F}, {0x0483, 0x0489}, {0x0591, 0x05BD}, {0x0610, 0x061A}, {0x064B, 0x065F},
                {0x0900, 0x0903}, {0x093A, 0x093C}, {0x093E, 0x094F}, {0x0E31, 0x0E31}, {0x0E34, 0x0E3A},
                {0x0E47, 0x0E4E}, {0x1AB0, 0x1AFF}, {0x1DC0, 0x1DFF}, {0x200C, 0x200D}, {0x20D0, 0x20FF},
                {0xFE00, 0xFE0F}, {0xFE20, 0xFE2F}, {0x1F3FB, 0x1F3FF}, {0xE0020, 0xE01EF}}};
            return std::any_of(Ranges.begin(), Ranges.end(),
                               [Code](const auto& Range) { return Code >= Range.first && Code <= Range.second; });
        }

        bool IsRegionalIndicator(char32_t Code) noexcept { return Code >= 0x1F1E6 && Code <= 0x1F1FF; }
    }

    std::size_t NextCharacter(std::string_view Text, std::size_t Index) noexcept
    {
        if (Index >= Text.size())
        {
            return Text.size();
        }
        const char32_t First = Decode(Text, Index);
        std::size_t At = NextBoundary(Text, Index);
        if (IsRegionalIndicator(First) && IsRegionalIndicator(Decode(Text, At)))
        {
            At = NextBoundary(Text, At);
        }
        while (At < Text.size())
        {
            const char32_t Code = Decode(Text, At);
            if (!Extends(Code))
            {
                break;
            }
            At = NextBoundary(Text, At);
            // A joiner also takes the symbol that follows it.
            if (Code == ZeroWidthJoiner && At < Text.size() && Decode(Text, At) >= 0x2000)
            {
                At = NextBoundary(Text, At);
            }
        }
        return At;
    }

    std::size_t PreviousCharacter(std::string_view Text, std::size_t Index) noexcept
    {
        Index = std::min(Index, Text.size());
        // Segmentation depends on what comes before, so scan from the start.
        std::size_t At = 0;
        for (std::size_t Next = NextCharacter(Text, At); Next < Index; Next = NextCharacter(Text, At))
        {
            At = Next;
        }
        return At;
    }

    std::size_t VisualColumn(std::string_view Text, std::size_t Index, std::size_t TabSize) noexcept
    {
        std::size_t Column = 0;
        for (std::size_t At = 0; At < Index && At < Text.size(); At = NextCharacter(Text, At))
        {
            Column += Text[At] == '\t' ? TabSize - Column % TabSize : 1;
        }
        return Column;
    }

    std::size_t IndexOfVisualColumn(std::string_view Text, std::size_t Column, std::size_t TabSize) noexcept
    {
        std::size_t At = 0;
        std::size_t Current = 0;
        while (At < Text.size())
        {
            const std::size_t Width = Text[At] == '\t' ? TabSize - Current % TabSize : 1;
            if (Current + Width > Column)
            {
                break;
            }
            Current += Width;
            At = NextCharacter(Text, At);
        }
        return At;
    }

    std::string FoldCase(std::string_view Text)
    {
        const auto Lower = [](char32_t Code) -> char32_t
        {
            const bool Even = Code % 2 == 0;
            if ((Code >= 0xC0 && Code <= 0xDE && Code != 0xD7) || (Code >= 0x391 && Code <= 0x3AB && Code != 0x3A2) ||
                (Code >= 0x410 && Code <= 0x42F))
            {
                return Code + 32;
            }
            if (Code >= 0x400 && Code <= 0x40F)
            {
                return Code + 80;
            }
            if (Code >= 0x388 && Code <= 0x38A)
            {
                return Code + 37;
            }
            if (Code == 0x38E || Code == 0x38F)
            {
                return Code + 63;
            }
            if (((Code >= 0x100 && Code <= 0x12F) || (Code >= 0x132 && Code <= 0x137) ||
                 (Code >= 0x14A && Code <= 0x177) || (Code >= 0x460 && Code <= 0x481) ||
                 (Code >= 0x48A && Code <= 0x4BF)) && Even)
            {
                return Code + 1;
            }
            if (((Code >= 0x139 && Code <= 0x148) || (Code >= 0x179 && Code <= 0x17E)) && !Even)
            {
                return Code + 1;
            }
            switch (Code)
            {
            case 0x178: return 0xFF;
            case 0x386: return 0x3AC;
            case 0x38C: return 0x3CC;
            case 0x3C2: return 0x3C3;
            default: return Code;
            }
        };

        std::string Result(Text);
        for (std::size_t At = 0; At < Text.size(); At = NextBoundary(Text, At))
        {
            const std::size_t Length = NextBoundary(Text, At) - At;
            if (Length == 1 && Text[At] >= 'A' && Text[At] <= 'Z')
            {
                Result[At] = static_cast<char>(Text[At] - 'A' + 'a');
            }
            else if (Length == 2)
            {
                const char32_t Code = Lower(Decode(Text, At));
                Result[At] = static_cast<char>(0xC0 | (Code >> 6));
                Result[At + 1] = static_cast<char>(0x80 | (Code & 0x3F));
            }
        }
        return Result;
    }
}
