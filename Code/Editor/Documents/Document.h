#pragma once

#include <PCH/PCH.h>
#include <Editor/TextEditor/TextEditor.h>

namespace Quoin
{
    using DocumentId = std::size_t;

    enum class LineEnding
    {
        Lf,
        CrLf
    };

    class Document
    {
    public:
        Document(DocumentId InId, std::filesystem::path InPath);

        Document(const Document&) = delete;
        Document& operator=(const Document&) = delete;

        DocumentId GetId() const noexcept { return Id; }
        // Empty until the document has a file name.
        const std::filesystem::path& GetPath() const noexcept { return Path; }
        LineEnding GetLineEnding() const noexcept { return Ending; }
        bool HasByteOrderMark() const noexcept { return ByteOrderMark; }

        TextEditor& GetEditor() noexcept { return Editor; }
        const TextEditor& GetEditor() const noexcept { return Editor; }

        bool IsModified() const noexcept { return Editor.GetRevision() != SavedRevision; }

        // File bytes to editor text. A file uses CRLF only if every line break
        // does; otherwise '\r' bytes are kept so saving does not alter them.
        void Decode(std::string_view Contents);
        std::string Encode() const;
        void MarkSaved(std::filesystem::path InPath);

        // What the file held when last loaded or saved, to notice other writers.
        const std::optional<std::size_t>& GetDiskHash() const noexcept { return DiskHash; }
        void SetDiskContents(std::string_view Contents) { DiskHash = std::hash<std::string_view>{}(Contents); }

    private:
        DocumentId Id;
        std::filesystem::path Path;
        TextEditor Editor;
        std::optional<std::size_t> DiskHash;
        std::size_t SavedRevision = 0;
        LineEnding Ending = LineEnding::Lf;
        bool ByteOrderMark = false;
    };
}
