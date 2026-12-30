#include <PCH/PCH.h>
#include <Interface/Terminal/TerminalPanel.h>
#include <Interface/Window/Icons.h>

#include <imgui.h>

namespace Quoin
{
    void DrawOutputLines(const char* Id, const std::vector<std::string>& Lines, const Fonts& Faces, float Height,
                         bool& ScrollDown)
    {
        ImGui::BeginChild(Id, ImVec2(0.0f, Height), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);
        ImGui::PushFont(Faces.Code, CodeFontSize - 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 2.0f));
        ImGuiListClipper Clipper;
        Clipper.Begin(static_cast<int>(Lines.size()));
        while (Clipper.Step())
        {
            for (int Index = Clipper.DisplayStart; Index < Clipper.DisplayEnd; ++Index)
            {
                const std::string& Line = Lines[static_cast<std::size_t>(Index)];
                ImGui::TextUnformatted(Line.data(), Line.data() + Line.size());
            }
        }
        if (std::exchange(ScrollDown, false))
        {
            ImGui::SetScrollHereY(1.0f);
        }
        ImGui::PopStyleVar();
        ImGui::PopFont();
        ImGui::EndChild();
    }

    void TerminalPanel::SetDirectory(std::filesystem::path Directory)
    {
        Shell.Stop();
        Text.Clear();
        Folder = std::move(Directory);
        Started = false;
        Failed = false;
    }

    bool TerminalPanel::Start()
    {
        if (Shell.IsRunning())
        {
            return true;
        }
        std::error_code Error;
        const std::filesystem::path Directory = Folder.empty() ? std::filesystem::current_path(Error) : Folder;
        Started = true;
        Failed = !Shell.StartShell(Directory);
        return !Failed;
    }

    void TerminalPanel::Pump()
    {
        if (!Shell.IsRunning())
        {
            return;
        }
        const std::string Bytes = Shell.Read();
        if (!Bytes.empty())
        {
            Text.Append(Bytes);
            ScrollDown = true;
        }
    }

    void TerminalPanel::Run(const std::string& CommandLine)
    {
        if (Start())
        {
            Shell.Write(CommandLine + "\n");
        }
    }

    void TerminalPanel::Interrupt()
    {
        if (Shell.IsRunning())
        {
            Shell.Interrupt();
        }
    }

    void TerminalPanel::Draw(const Fonts& Faces)
    {
        if (!Started)
        {
            Start();
        }
        if (Failed)
        {
            ImGui::TextDisabled("A terminal is not available on this system.");
            return;
        }
        const float Footer = ImGui::GetFrameHeightWithSpacing();
        DrawOutputLines("TerminalText", Text.GetLines(), Faces, -Footer, ScrollDown);
        if (!Shell.IsRunning())
        {
            if (ImGui::Button("Start a new shell"))
            {
                Text.Clear();
                Start();
            }
            return;
        }
        ImGui::SetNextItemWidth(std::max(100.0f, ImGui::GetContentRegionAvail().x - 190.0f));
        ImGui::PushFont(Faces.Code, CodeFontSize - 1.0f);
        const bool Entered = ImGui::InputTextWithHint("##Command", "Type a command and press Enter", Input.data(),
                                                      Input.size(), ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::PopFont();
        if (Entered)
        {
            Shell.Write(std::string(Input.data()) + "\n");
            Input[0] = '\0';
            ImGui::SetKeyboardFocusHere(-1);
        }
        ImGui::SameLine();
        if (ImGui::Button("Ctrl+C"))
        {
            Interrupt();
        }
        ImGui::SameLine();
        if (ImGui::Button("Clear"))
        {
            Text.Clear();
        }
    }
}
