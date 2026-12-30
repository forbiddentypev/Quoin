#include <PCH/PCH.h>
#include <Editor/Documents/DocumentEvents.h>
#include <Editor/Documents/DocumentManager.h>

namespace Quoin
{
    namespace
    {
        std::filesystem::path Canonicalize(const std::filesystem::path& Path)
        {
            std::error_code Error;
            const std::filesystem::path Result = std::filesystem::weakly_canonical(std::filesystem::absolute(Path), Error);
            return Error ? Path : Result;
        }
    }

    DocumentManager::DocumentManager(EventBus& InEvents, DocumentStorage& InStorage)
        : Events(InEvents), Storage(InStorage)
    {
    }

    Document& DocumentManager::Add(std::unique_ptr<Document> Added)
    {
        Document& Result = *Added;
        const DocumentId Id = Result.GetId();
        Result.GetEditor().SetChangeListener([this, Id] { Events.Publish(DocumentChangedEvent(Id)); });
        Documents.emplace(Id, std::move(Added));
        Events.Publish(DocumentOpenedEvent(Id));
        return Result;
    }

    Document& DocumentManager::New(std::filesystem::path Path)
    {
        if (!Path.empty())
        {
            if (Document* Existing = FindByPath(Path))
            {
                return *Existing;
            }
        }
        return Add(std::make_unique<Document>(++LastId, std::move(Path)));
    }

    Document* DocumentManager::Open(const std::filesystem::path& Path)
    {
        if (Document* Existing = FindByPath(Path))
        {
            return Existing;
        }
        const std::optional<std::string> Contents = Storage.Load(Path);
        if (!Contents)
        {
            return nullptr;
        }
        auto Opened = std::make_unique<Document>(++LastId, Path);
        Opened->Decode(*Contents);
        return &Add(std::move(Opened));
    }

    bool DocumentManager::Save(DocumentId Id)
    {
        const Document* Target = Find(Id);
        return Target && !Target->GetPath().empty() && SaveAs(Id, std::filesystem::path(Target->GetPath()));
    }

    bool DocumentManager::SaveAs(DocumentId Id, const std::filesystem::path& Path)
    {
        Document* Target = Find(Id);
        if (!Target || Path.empty())
        {
            return false;
        }
        // Two documents must not own the same file.
        const Document* Owner = FindByPath(Path);
        if ((Owner && Owner != Target) || !Storage.Save(Path, Target->Encode()))
        {
            return false;
        }
        Target->MarkSaved(Path);
        Events.Publish(DocumentSavedEvent(Id));
        return true;
    }

    bool DocumentManager::Close(DocumentId Id, bool DiscardChanges)
    {
        const Document* Target = Find(Id);
        if (!Target || (Target->IsModified() && !DiscardChanges))
        {
            return false;
        }
        Documents.erase(Id);
        Events.Publish(DocumentClosedEvent(Id));
        return true;
    }

    Document* DocumentManager::Find(DocumentId Id) noexcept
    {
        const auto Found = Documents.find(Id);
        return Found == Documents.end() ? nullptr : Found->second.get();
    }

    Document* DocumentManager::FindByPath(const std::filesystem::path& Path) noexcept
    {
        const std::filesystem::path Wanted = Canonicalize(Path);
        for (const auto& [Id, Candidate] : Documents)
        {
            if (!Candidate->GetPath().empty() && Canonicalize(Candidate->GetPath()) == Wanted)
            {
                return Candidate.get();
            }
        }
        return nullptr;
    }
}
