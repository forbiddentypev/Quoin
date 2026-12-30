#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    struct EditorWindowState;

    // One window with its renderer and UI context.
    class EditorWindow
    {
    public:
        EditorWindow();
        ~EditorWindow();

        EditorWindow(const EditorWindow&) = delete;
        EditorWindow& operator=(const EditorWindow&) = delete;

        // FontPath may be empty, which picks a common monospace font if present.
        bool Open(const std::string& Title, int Width, int Height, const std::filesystem::path& FontPath = {});
        void Close() noexcept;

        // Processes input, calls Draw once and presents the result. Waits briefly
        // when idle. CloseRequested tells Draw that the user asked to close.
        void Frame(const std::function<void(bool CloseRequested)>& Draw);
        void SetTitle(const std::string& Title);
        const std::string& GetError() const noexcept { return Error; }

    private:
        std::unique_ptr<EditorWindowState> State;
        std::string Error;
    };
}
