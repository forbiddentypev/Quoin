#pragma once

#include <PCH/PCH.h>
#include <Build/Profiles/BuildProfile.h>

namespace Quoin
{
    // Where a profile is built: <Root>/build/<Profile>.
    std::filesystem::path GetBuildDirectory(const std::filesystem::path& Root, BuildProfile Profile);

    // A shell command that configures and builds, or nothing if Root has no
    // CMakeLists.txt.
    std::optional<std::string> MakeCMakeBuildCommand(const std::filesystem::path& Root, BuildProfile Profile);
}
