#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

namespace Quoin
{
    // Opens a window that edits one file at a time and runs it through App until
    // the user closes it. App must not be initialized yet. An empty path, or one
    // that does not exist, starts an empty document. Returns false on failure.
    bool RunEditor(Application& App, const std::filesystem::path& Path);
}
