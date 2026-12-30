#pragma once

#include <PCH/PCH.h>
#include <Interface/Window/Theme.h>

#include <Platform/Platform.h>

namespace Quoin
{
    // A shell in the imported folder, with a line of input.
    class TerminalPanel
    {
    public:
        // Ends any running shell; the next one starts in Directory.
        void SetDirectory(std::filesystem::path Directory);
        // Reads waiting output. Call every frame, shown or not.
        void Pump();
        void Draw(const Fonts& Faces);
        // Sends a command line to the shell, starting it if needed.
        void Run(const std::string& CommandLine);
        void Interrupt();

    private:
        bool Start();

        Process Shell;
        OutputText Text;
        std::filesystem::path Folder;
        std::array<char, 1024> Input{};
        bool Started = false;
        bool Failed = false;
        bool ScrollDown = true;
    };

    // Lines of process output in a scrolling region.
    void DrawOutputLines(const char* Id, const std::vector<std::string>& Lines, const Fonts& Faces, float Height,
                         bool& ScrollDown);
}
