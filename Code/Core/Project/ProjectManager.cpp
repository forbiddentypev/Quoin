#include <PCH/PCH.h>
#include <Core/Project/ProjectManager.h>
#include <Core/Project/ProjectEvents.h>

namespace Quoin
{
    bool ProjectManager::Create(ProjectMetadata Metadata)
    {
        return Open(std::move(Metadata), ProjectState::Unsaved);
    }

    bool ProjectManager::Load(const std::filesystem::path& RootDirectory, ProjectStorage& Storage)
    {
        if (Active)
        {
            return false;
        }
        std::optional<ProjectMetadata> Metadata = Storage.Load(RootDirectory);
        return Metadata && Open(std::move(*Metadata), ProjectState::Saved);
    }

    bool ProjectManager::Save(ProjectStorage& Storage)
    {
        if (!Active || !Storage.Save(Active->GetMetadata()))
        {
            return false;
        }
        Active->MarkSaved();
        return true;
    }

    bool ProjectManager::Close()
    {
        if (!Active)
        {
            return false;
        }
        const ProjectClosedEvent Closed(Active->GetMetadata());
        Active.reset();
        Events.Publish(Closed);
        return true;
    }

    bool ProjectManager::Open(ProjectMetadata Metadata, ProjectState State)
    {
        if (Active || Metadata.Name.empty() || Metadata.RootDirectory.empty())
        {
            return false;
        }
        // The event carries its own copy: a handler may close the project.
        const ProjectOpenedEvent Opened(Metadata);
        Active.emplace(std::move(Metadata), State);
        Events.Publish(Opened);
        return true;
    }
}
