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
        bool Save(DocumentId Id);
        bool SaveAs(DocumentId Id, const std::filesystem::path& Path);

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
