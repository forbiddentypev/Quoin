#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    // The checked-out branch, or a short commit id when detached, read from the
    // repository that contains Directory. Empty if there is none.
    std::string ReadGitBranch(const std::filesystem::path& Directory);
}
