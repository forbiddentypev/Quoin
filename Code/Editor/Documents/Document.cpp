#include <PCH/PCH.h>
#include <Editor/Documents/Document.h>

namespace Quoin
{
    namespace
    {
        constexpr std::string_view Utf8ByteOrderMark = "\xEF\xBB\xBF";
    }

    Document::Document(DocumentId InId, std::filesystem::path InPath)
        : Id(InId), Path(std::move(InPath))
    {
    }

    void Document::Decode(std::string_view Contents)
    {
        ByteOrderMark = Contents.starts_with(Utf8ByteOrderMark);
        if (ByteOrderMark)
        {
            Contents.remove_prefix(Utf8ByteOrderMark.size());
        }

        bool AllCrLf = Contents.find('\n') != std::string_view::npos;
        for (std::size_t Break = Contents.find('\n'); AllCrLf && Break != std::string_view::npos;
             Break = Contents.find('\n', Break + 1))
        {
            AllCrLf = Break > 0 && Contents[Break - 1] == '\r';
        }
        Ending = AllCrLf ? LineEnding::CrLf : LineEnding::Lf;

        std::string Text;
        Text.reserve(Contents.size());
        for (std::size_t Index = 0; Index < Contents.size(); ++Index)
        {
            const bool Dropped = AllCrLf && Contents[Index] == '\r' && Index + 1 < Contents.size() &&
                                 Contents[Index + 1] == '\n';
            if (!Dropped)
            {
                Text += Contents[Index];
            }
        }
        Editor.Reset(Text);
        SavedRevision = Editor.GetRevision();
    }

    std::string Document::Encode() const
    {
        std::string Contents(ByteOrderMark ? Utf8ByteOrderMark : std::string_view());
        const TextBuffer& Buffer = Editor.GetBuffer();
        for (std::size_t Line = 0; Line < Buffer.GetLineCount(); ++Line)
        {
            if (Line > 0)
            {
                Contents += Ending == LineEnding::CrLf ? "\r\n" : "\n";
            }
            Contents += Buffer.GetLine(Line);
        }
        return Contents;
    }

    void Document::MarkSaved(std::filesystem::path InPath)
    {
        Path = std::move(InPath);
        SavedRevision = Editor.GetRevision();
        Editor.BreakUndoGroup();
    }
}
