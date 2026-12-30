#pragma once

#include <PCH/PCH.h>
#include <Interface/Window/Theme.h>

#include <Build/Build.h>
#include <Platform/Platform.h>

namespace Quoin
{
    // Runs a CMake build, shows its output and collects compiler messages.
    class BuildOutput
    {
    public:
        // Fails if a build is running or Root has no CMakeLists.txt.
        bool Start(const std::filesystem::path& Root, BuildProfile Profile);
        void Stop();
        void Clear();
        // Returns true once, when the messages of a build have changed.
        bool Pump();
        void Draw(const Fonts& Faces);

        bool IsRunning() const noexcept { return Running; }
        const std::vector<CompilerMessage>& GetMessages() const noexcept { return Messages; }

    private:
        void Collect();

        Process Command;
        OutputText Text;
        std::vector<CompilerMessage> Messages;
        std::filesystem::path Directory;
        std::string Status = "No build has run.";
        bool Running = false;
        bool Changed = false;
        bool ScrollDown = true;
    };
}
