#pragma once

#include <PCH/PCH.h>
#include <Core/Events/EventBus.h>
#include <Core/Project/Project.h>
#include <Core/Project/ProjectStorage.h>

namespace Quoin
{
    // Owns the single active project. Nothing here touches the filesystem;
    // persistence goes through the ProjectStorage passed by the caller.
    class ProjectManager
    {
    public:
        explicit ProjectManager(EventBus& InEvents) : Events(InEvents) {}

        ProjectManager(const ProjectManager&) = delete;
        ProjectManager& operator=(const ProjectManager&) = delete;

        // Both fail if a project is already open or the metadata is incomplete.
        bool Create(ProjectMetadata Metadata);
        bool Load(const std::filesystem::path& RootDirectory, ProjectStorage& Storage);

        bool Save(ProjectStorage& Storage);
        // Discards unsaved state. Returns false if no project is open.
        bool Close();

        // Null if no project is open. Invalidated by Close.
        const Project* GetActive() const noexcept { return Active ? &*Active : nullptr; }

    private:
        bool Open(ProjectMetadata Metadata, ProjectState State);

        EventBus& Events;
        std::optional<Project> Active;
    };
}
