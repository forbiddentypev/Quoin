#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    enum class BuildProfile
    {
        Debug,
        Release,
        RelWithDebInfo
    };

    constexpr std::array<std::string_view, 3> BuildProfileNames{"Debug", "Release", "RelWithDebInfo"};

    constexpr std::string_view GetBuildProfileName(BuildProfile Profile) noexcept
    {
        return BuildProfileNames[static_cast<std::size_t>(Profile)];
    }
}
