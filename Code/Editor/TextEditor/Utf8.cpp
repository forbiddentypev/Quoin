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
}
