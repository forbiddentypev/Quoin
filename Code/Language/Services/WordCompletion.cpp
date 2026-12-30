#include <PCH/PCH.h>
#include <Language/Services/WordCompletion.h>

namespace Quoin
{
    namespace
    {
        bool IsWordByte(char Character) noexcept
        {
            const auto Byte = static_cast<unsigned char>(Character);
            return Byte >= 0x80 || Byte == '_' || (Byte >= '0' && Byte <= '9') || (Byte >= 'a' && Byte <= 'z') ||
                   (Byte >= 'A' && Byte <= 'Z');
        }
    }

    std::vector<CompletionItem> WordCompletionProvider::Complete(const TextBuffer& Buffer, TextPosition Position)
    {
        const std::string& Current = Buffer.GetLine(Position.Line);
        std::size_t Start = Position.Column;
        while (Start > 0 && IsWordByte(Current[Start - 1]))
        {
            --Start;
        }
        const std::string Prefix = Current.substr(Start, Position.Column - Start);
        if (Prefix.empty())
        {
            return {};
        }

        std::map<std::string, std::string> Words;
        const auto Consider = [&](std::string_view Word, const char* Detail)
        {
            if (Word.size() > Prefix.size() && Word.starts_with(Prefix))
            {
                Words.try_emplace(std::string(Word), Detail);
            }
        };
        for (const std::string_view Keyword : Language.GetKeywords())
        {
            Consider(Keyword, "keyword");
        }
        for (std::size_t Number = 0; Number < Buffer.GetLineCount() && Words.size() < 200; ++Number)
        {
            const std::string_view Line = Buffer.GetLine(Number);
            for (std::size_t At = 0; At < Line.size();)
            {
                std::size_t End = At;
                while (End < Line.size() && IsWordByte(Line[End]))
                {
                    ++End;
                }
                if (End > At && !(Line[At] >= '0' && Line[At] <= '9'))
                {
                    Consider(Line.substr(At, End - At), "word");
                }
                At = std::max(End, At + 1);
            }
        }

        std::vector<CompletionItem> Items;
        for (const auto& [Word, Detail] : Words)
        {
            Items.push_back({Word, Word, Detail});
        }
        return Items;
    }
}
