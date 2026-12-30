#include <PCH/PCH.h>
#include <Editor/TextEditor/EditorSettings.h>

namespace Quoin
{
    EditorSettings EditorSettings::From(const ConfigurationStore& Store)
    {
        EditorSettings Settings;

        const std::string TabSize = Store.GetOr("Editor.TabSize", "");
        std::size_t Value = 0;
        const bool Digits = !TabSize.empty() && TabSize.size() <= 2 &&
                            TabSize.find_first_not_of("0123456789") == std::string::npos;
        for (const char Digit : Digits ? TabSize : std::string())
        {
            Value = Value * 10 + static_cast<std::size_t>(Digit - '0');
        }
        if (Value >= 1 && Value <= 16)
        {
            Settings.TabSize = Value;
        }

        const auto ReadFlag = [&](std::string_view Key, bool& Flag)
        {
            const std::string Text = Store.GetOr(Key, "");
            if (Text == "true" || Text == "false")
            {
                Flag = Text == "true";
            }
        };
        ReadFlag("Editor.InsertSpaces", Settings.InsertSpaces);
        ReadFlag("Editor.ShowLineNumbers", Settings.ShowLineNumbers);
        return Settings;
    }
}
