#include <PCH/PCH.h>
#include <External/ToolIntegrations/GitBranch.h>

namespace Quoin
{
    std::string ReadGitBranch(const std::filesystem::path& Directory)
    {
        const auto FirstLine = [](const std::filesystem::path& File)
        {
            std::ifstream Stream(File);
            std::string Line;
            std::getline(Stream, Line);
            return Line;
        };
        std::error_code Error;
        std::filesystem::path At = std::filesystem::absolute(Directory, Error);
        while (!Error && !At.empty())
        {
            std::filesystem::path Git = At / ".git";
            if (std::filesystem::exists(Git, Error))
            {
                // Worktrees and submodules use a file that points elsewhere.
                if (std::filesystem::is_regular_file(Git, Error))
                {
                    const std::string Link = FirstLine(Git);
                    if (!Link.starts_with("gitdir: "))
                    {
                        return {};
                    }
                    Git = At / Link.substr(8);
                }
                const std::string Head = FirstLine(Git / "HEAD");
                if (Head.starts_with("ref: refs/heads/"))
                {
                    return Head.substr(16);
                }
                return Head.substr(0, 8);
            }
            if (At == At.parent_path())
            {
                break;
            }
            At = At.parent_path();
        }
        return {};
    }
}
