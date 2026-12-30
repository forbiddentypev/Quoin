#include <PCH/PCH.h>

#include <Editor/Editor.h>

#include <Interface/Panels/EditorPanel.h>
#include <Interface/Window/EditorHost.h>
#include <Interface/Window/EditorWindow.h>

namespace Quoin
{
    bool RunEditor(Application& App, const std::filesystem::path& Path)
    {
        FileDocumentStorage Storage;
        DocumentManager Documents(App.GetEvents(), Storage);

        Document* Initial = nullptr;
        std::error_code Error;
        if (Path.empty() || std::filesystem::status(Path, Error).type() == std::filesystem::file_type::not_found)
        {
            Initial = &Documents.New(Path);
        }
        else
        {
            // Never replace an existing but unreadable file with an empty one.
            Initial = Documents.Open(Path);
        }
        if (!Initial)
        {
            std::cerr << "Cannot open " << Path.string() << '\n';
            return false;
        }

        if (!App.Initialize())
        {
            std::cerr << "Application initialization failed\n";
            return false;
        }

        EditorWindow Window;
        if (!Window.Open("Quoin", 1000, 700, App.GetConfiguration().GetOr("Editor.FontPath", "")))
        {
            std::cerr << "Cannot open the window: " << Window.GetError() << '\n';
            App.Shutdown();
            return false;
        }

        const DiagnosticStore Diagnostics;
        const PlainTextHighlighter Highlighter;
        EditorPanel Panel(Documents, Diagnostics, Highlighter, EditorSettings::From(App.GetConfiguration()),
                          Initial->GetId());

        const bool Ran = App.Run([&](Application& Running)
        {
            Window.Frame([&](bool CloseRequested) { Panel.Draw(CloseRequested); });
            if (const Document* Current = Documents.Find(Panel.GetCurrent()))
            {
                const std::string Name = Current->GetPath().empty() ? "Untitled"
                                                                    : Current->GetPath().filename().string();
                Window.SetTitle(Name + (Current->IsModified() ? " * - Quoin" : " - Quoin"));
            }
            if (Panel.WantsExit())
            {
                Running.RequestExit();
            }
        });
        Window.Close();
        App.Shutdown();
        return Ran;
    }
}
