#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    struct CompilerMessage
    {
        std::filesystem::path File;
        // One-based, as compilers report them. Column is 0 if not given.
        std::size_t Line = 0;
        std::size_t Column = 0;
        bool IsError = true;
        std::string Text;
    };

    // Reads one line of GCC, Clang or MSVC output.
    std::optional<CompilerMessage> ParseCompilerMessage(std::string_view Line);
}
