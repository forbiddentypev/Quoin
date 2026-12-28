#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    enum class WorkspaceState
    {
        Closed,
        Open
    };

    // A named set of project directories. Layouts, sessions and persistence are
    // not part of this foundation.
    class Workspace
    {
    public:
        // Fails if already open or the name is empty.
        bool Open(std::string NewName);
        void Close() noexcept;

        // Paths are compared lexically after normalization.
        bool AddProject(const std::filesystem::path& RootDirectory);
        bool RemoveProject(const std::filesystem::path& RootDirectory);

        WorkspaceState GetState() const noexcept { return State; }
        const std::string& GetName() const noexcept { return Name; }
        const std::vector<std::filesystem::path>& GetProjects() const noexcept { return Projects; }

    private:
        static std::filesystem::path Normalize(const std::filesystem::path& RootDirectory);

        WorkspaceState State = WorkspaceState::Closed;
        std::string Name;
        std::vector<std::filesystem::path> Projects;
    };
}
