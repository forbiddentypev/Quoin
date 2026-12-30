#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

namespace Quoin
{
    struct EditorSettings
    {
        std::size_t TabSize = 4;
        bool InsertSpaces = true;
        bool ShowLineNumbers = true;

        // Reads "Editor.TabSize" (1 to 16), "Editor.InsertSpaces" and
        // "Editor.ShowLineNumbers". Missing or invalid values keep the default.
        static EditorSettings From(const ConfigurationStore& Store);
    };
}
