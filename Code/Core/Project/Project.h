#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    struct ProjectMetadata
    {
        std::string Name;
        std::filesystem::path RootDirectory;
    };

    enum class ProjectState
    {
        Unsaved,
        Saved
    };

    class Project
    {
    public:
        Project(ProjectMetadata InMetadata, ProjectState InState)
            : Metadata(std::move(InMetadata)), State(InState)
        {
        }

        const ProjectMetadata& GetMetadata() const noexcept { return Metadata; }
        ProjectState GetState() const noexcept { return State; }
        void MarkSaved() noexcept { State = ProjectState::Saved; }

    private:
        ProjectMetadata Metadata;
        ProjectState State;
    };
}
