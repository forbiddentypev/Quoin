#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    // "C++", "CMake" or "Plain Text", from the file name alone.
    std::string_view DetectLanguage(const std::filesystem::path& Path);
}
