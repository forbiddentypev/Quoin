#include <PCH/PCH.h>
#include <Core/Workspace/Workspace.h>

namespace Quoin
{
    bool Workspace::Open(std::string NewName)
    {
        if (State == WorkspaceState::Open || NewName.empty())
        {
            return false;
        }
        Name = std::move(NewName);
        State = WorkspaceState::Open;
        return true;
    }

    void Workspace::Close() noexcept
    {
        State = WorkspaceState::Closed;
        Name.clear();
        Projects.clear();
    }

    bool Workspace::AddProject(const std::filesystem::path& RootDirectory)
    {
        if (State != WorkspaceState::Open || RootDirectory.empty())
        {
            return false;
        }
        std::filesystem::path Normalized = Normalize(RootDirectory);
        if (std::find(Projects.begin(), Projects.end(), Normalized) != Projects.end())
        {
            return false;
        }
        Projects.push_back(std::move(Normalized));
        return true;
    }

    bool Workspace::RemoveProject(const std::filesystem::path& RootDirectory)
    {
        return std::erase(Projects, Normalize(RootDirectory)) > 0;
    }

    std::filesystem::path Workspace::Normalize(const std::filesystem::path& RootDirectory)
    {
        std::filesystem::path Result = RootDirectory.lexically_normal();
        // "Root/" and "Root" name the same directory.
        if (!Result.has_filename() && Result.has_relative_path())
        {
            Result = Result.parent_path();
        }
        return Result;
    }
}
