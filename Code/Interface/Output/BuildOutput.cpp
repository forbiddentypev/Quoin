#include <PCH/PCH.h>
#include <Interface/Output/BuildOutput.h>
#include <Interface/Terminal/TerminalPanel.h>

#include <imgui.h>

namespace Quoin
{
    bool BuildOutput::Start(const std::filesystem::path& Root, BuildProfile Profile)
    {
        if (Running)
        {
            return false;
        }
        const std::optional<std::string> Line = MakeCMakeBuildCommand(Root, Profile);
        if (!Line)
        {
            Status = "There is no CMakeLists.txt in the imported folder.";
            return false;
        }
        Clear();
        Directory = GetBuildDirectory(Root, Profile);
        if (!Command.StartCommand(*Line, Root))
        {
            Status = "The build could not be started.";
            return false;
        }
        Text.Append("$ " + *Line + "\n");
        Status = "Building " + std::string(GetBuildProfileName(Profile)) + "...";
        Running = true;
        return true;
    }

    void BuildOutput::Stop()
    {
        if (Running)
        {
            Command.Stop();
            Running = false;
            Status = "Build stopped.";
            Collect();
        }
    }

    void BuildOutput::Clear()
    {
        if (Running)
        {
            return;
        }
        Text.Clear();
        Messages.clear();
        Status = "No build has run.";
        Changed = true;
    }

    void BuildOutput::Collect()
    {
        Messages.clear();
        for (const std::string& Line : Text.GetLines())
        {
            if (std::optional<CompilerMessage> Message = ParseCompilerMessage(Line))
            {
                if (Message->File.is_relative())
                {
                    Message->File = (Directory / Message->File).lexically_normal();
                }
                Messages.push_back(std::move(*Message));
            }
        }
        Changed = true;
    }

    bool BuildOutput::Pump()
    {
        if (Running)
        {
            const std::string Bytes = Command.Read();
            if (!Bytes.empty())
            {
                Text.Append(Bytes);
                ScrollDown = true;
            }
            if (!Command.IsRunning())
            {
                Running = false;
                const int Code = Command.GetExitCode().value_or(-1);
                Status = Code == 0 ? "Build succeeded." : "Build failed with exit code " + std::to_string(Code) + ".";
                Collect();
            }
        }
        return std::exchange(Changed, false);
    }

    void BuildOutput::Draw(const Fonts& Faces)
    {
        ImGui::TextDisabled("%s", Status.c_str());
        DrawOutputLines("BuildText", Text.GetLines(), Faces, 0.0f, ScrollDown);
    }
}
