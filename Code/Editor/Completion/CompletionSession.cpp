#include <PCH/PCH.h>
#include <Editor/Completion/CompletionSession.h>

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

    void CompletionSession::AddProvider(std::shared_ptr<CompletionProvider> Provider)
    {
        if (Provider)
        {
            Providers.push_back(std::move(Provider));
        }
    }

    bool CompletionSession::Request(const TextEditor& Editor)
    {
        Cancel();
        for (const auto& Provider : Providers)
        {
            std::vector<CompletionItem> Provided = Provider->Complete(Editor.GetBuffer(), Editor.GetCursor());
            Items.insert(Items.end(), std::make_move_iterator(Provided.begin()),
                         std::make_move_iterator(Provided.end()));
        }
        Source = &Editor;
        Position = Editor.GetCursor();
        Revision = Editor.GetRevision();
        return !Items.empty();
    }

    void CompletionSession::Cancel() noexcept
    {
        Items.clear();
        Selected = 0;
        Source = nullptr;
    }

    bool CompletionSession::Select(std::size_t Index) noexcept
    {
        if (Index >= Items.size())
        {
            return false;
        }
        Selected = Index;
        return true;
    }

    bool CompletionSession::Apply(TextEditor& Editor)
    {
        if (Items.empty() || Source != &Editor || Editor.GetRevision() != Revision || Editor.GetCursor() != Position)
        {
            return false;
        }
        const std::string& Line = Editor.GetBuffer().GetLine(Position.Line);
        std::size_t Start = Position.Column;
        while (Start > 0 && IsWordByte(Line[Start - 1]))
        {
            --Start;
        }
        Editor.ReplaceRange({{Position.Line, Start}, Position}, Items[Selected].InsertText);
        Cancel();
        return true;
    }
}
