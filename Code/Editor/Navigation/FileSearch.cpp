#include <PCH/PCH.h>
#include <Editor/Navigation/FileSearch.h>
#include <Editor/TextEditor/Utf8.h>

namespace Quoin::Navigation
{
    std::vector<FileMatch> SearchFiles(const std::filesystem::path& Root, std::string_view Query, bool CaseSensitive,
                                       std::size_t Limit)
    {
        std::vector<FileMatch> Matches;
        if (Query.empty())
        {
            return Matches;
        }
        const std::string Wanted = CaseSensitive ? std::string(Query) : Utf8::FoldCase(Query);

        std::error_code Error;
        std::filesystem::recursive_directory_iterator Entry(
            Root, std::filesystem::directory_options::skip_permission_denied, Error);
        const std::filesystem::recursive_directory_iterator End;
        for (; !Error && Entry != End && Matches.size() < Limit; Entry.increment(Error))
        {
            const std::string Name = Entry->path().filename().string();
            std::error_code Ignored;
            if (Entry->is_directory(Ignored))
            {
                if (Name.starts_with('.') || Name == "build" || Name == "ThirdParty" || Name == "node_modules")
                {
                    Entry.disable_recursion_pending();
                }
                continue;
            }
            if (!Entry->is_regular_file(Ignored) || Entry->file_size(Ignored) > 2 * 1024 * 1024)
            {
                continue;
            }
            std::ifstream Stream(Entry->path(), std::ios::binary);
            std::string Line;
            for (std::size_t Number = 0; Matches.size() < Limit && std::getline(Stream, Line); ++Number)
            {
                if (Line.find('\0') != std::string::npos)
                {
                    break;
                }
                const std::string Folded = CaseSensitive ? Line : Utf8::FoldCase(Line);
                const std::size_t Column = Folded.find(Wanted);
                if (Column != std::string::npos)
                {
                    Matches.push_back({Entry->path(), Number, Column, Line.substr(0, 200)});
                }
            }
        }
        return Matches;
    }
}
