#include <PCH/PCH.h>
#include <Build/CMake/CMakeCommand.h>

#include <Platform/Platform.h>

namespace Quoin
{
    std::filesystem::path GetBuildDirectory(const std::filesystem::path& Root, BuildProfile Profile)
    {
        return Root / "build" / GetBuildProfileName(Profile);
    }

    std::optional<std::string> MakeCMakeBuildCommand(const std::filesystem::path& Root, BuildProfile Profile)
    {
        std::error_code Error;
        if (!std::filesystem::is_regular_file(Root / "CMakeLists.txt", Error))
        {
            return std::nullopt;
        }
        const std::string Source = QuoteForShell(Root.string());
        const std::string Output = QuoteForShell(GetBuildDirectory(Root, Profile).string());
        const std::string Type(GetBuildProfileName(Profile));
        return "cmake -S " + Source + " -B " + Output + " -DCMAKE_BUILD_TYPE=" + Type + " && cmake --build " + Output +
               " --config " + Type;
    }
}
