#include <PCH/PCH.h>
#include <Interface/Window/EditorHost.h>
#include <Interface/Window/Workbench.h>

namespace Quoin
{
    bool RunEditor(Application& App, const std::filesystem::path& Path)
    {
        if (!App.Initialize())
        {
            std::cerr << "Application initialization failed\n";
            return false;
        }

        EditorWindow Window;
        if (!Window.Open("Quoin", App.GetConfiguration().GetOr("Editor.FontPath", "")))
        {
            std::cerr << "Cannot open the window: " << Window.GetError() << '\n';
            App.Shutdown();
            return false;
        }

        bool Ran = false;
        {
            Workbench Bench(App, Window);
            if (Bench.OpenInitial(Path))
            {
                Ran = App.Run([&](Application& Running)
                {
                    Window.Frame([&](bool CloseRequested) { Bench.Draw(CloseRequested); });
                    Window.SetTitle(Bench.GetTitle());
                    if (Bench.WantsExit())
                    {
                        Running.RequestExit();
                    }
                });
            }
            else
            {
                std::cerr << "Cannot open " << Path.string() << '\n';
            }
        }
        Window.Close();
        App.Shutdown();
        return Ran;
    }
}
