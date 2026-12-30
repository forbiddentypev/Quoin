#pragma once

#include <PCH/PCH.h>
#include <Interface/Window/Theme.h>

namespace Quoin
{
    struct EditorWindowState;

    // The main window, without the system's title bar, with its renderer and UI
    // context. It opens centred at a default size that fits the screen.
    class EditorWindow
    {
    public:
        EditorWindow();
        ~EditorWindow();

        EditorWindow(const EditorWindow&) = delete;
        EditorWindow& operator=(const EditorWindow&) = delete;

        bool Open(const std::string& Title, const std::filesystem::path& CodeFont = {});
        void Close() noexcept;

        // Processes input, calls Draw once and presents the result. Waits briefly
        // when idle. CloseRequested tells Draw that the user asked to close.
        void Frame(const std::function<void(bool CloseRequested)>& Draw);
        void SetTitle(const std::string& Title);

        void Minimize();
        void ToggleMaximize();
        bool IsMaximized() const;
        // The part of the title bar that moves the window, in window coordinates.
        void SetDragArea(float Left, float Right, float Height);

        const Fonts& GetFonts() const noexcept { return LoadedFonts; }
        const std::string& GetError() const noexcept { return Error; }

    private:
        std::unique_ptr<EditorWindowState> State;
        Fonts LoadedFonts;
        std::string Error;
    };
}
