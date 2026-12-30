#include <PCH/PCH.h>
#include <Language/Detection/LanguageDetection.h>

namespace Quoin
{
    std::string_view DetectLanguage(const std::filesystem::path& Path)
    {
        const std::string Name = Path.filename().string();
        const std::string Extension = Path.extension().string();
        if (Name == "CMakeLists.txt" || Extension == ".cmake")
        {
            return "CMake";
        }
        for (const std::string_view Known : {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl"})
        {
            if (Extension == Known)
            {
                return "C++";
            }
        }
        return "Plain Text";
    }
}
