#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

#include <Editor/Documents/Document.h>
#include <Editor/Documents/DocumentStorage.h>

namespace Quoin
{
    // Owns open documents. The bus and storage must outlive the manager.
    // Event handlers must not close the document that raised the event.
    class DocumentManager
    {
    public:
        DocumentManager(EventBus& InEvents, DocumentStorage& InStorage);

        // An empty document. A non-empty Path names the file it will be saved to.
        Document& New(std::filesystem::path Path = {});
        // Returns the existing document if the file is already open, or null if
        // the file cannot be read.
        Document* Open(const std::filesystem::path& Path);

        // Fails if the document is unknown, has no path or cannot be written.
        // Also fails, unless Overwrite is set, if another program changed the
        // file, or if SaveAs would replace a different existing file.
        bool Save(DocumentId Id, bool Overwrite = false);
        bool SaveAs(DocumentId Id, const std::filesystem::path& Path, bool Overwrite = false);

        // True if the file no longer holds what was last loaded or saved.
        bool HasExternalChange(DocumentId Id);
        // Accepts the file as it is now without loading it, so that the user's
        // choice to keep their own text is not asked again.
        void AcknowledgeExternalChange(DocumentId Id);
        // Replaces the text with the file's, discarding changes and history.
        bool Reload(DocumentId Id);

        // In opening order.
        std::vector<DocumentId> GetIds() const;

        // Refuses to close a modified document unless DiscardChanges is set.
        bool Close(DocumentId Id, bool DiscardChanges = false);

        Document* Find(DocumentId Id) noexcept;
        std::size_t GetCount() const noexcept { return Documents.size(); }

    private:
        Document& Add(std::unique_ptr<Document> Added);
        Document* FindByPath(const std::filesystem::path& Path) noexcept;

        EventBus& Events;
        DocumentStorage& Storage;
        std::map<DocumentId, std::unique_ptr<Document>> Documents;
        DocumentId LastId = 0;
    };
}
