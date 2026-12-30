#include <PCH/PCH.h>
#include <Interface/Window/Icons.h>
#include <Interface/Window/Workbench.h>

#include <imgui.h>

namespace Quoin
{
    namespace
    {
        struct FileStyle
        {
            const char* Icon;
            std::uint32_t Color;
        };

        FileStyle StyleOf(const std::filesystem::path& Path)
        {
            const std::string_view Language = DetectLanguage(Path);
            if (Language == "C++")
            {
                const std::string Extension = Path.extension().string();
                const bool Header = !Extension.empty() && Extension[1] == 'h';
                return {Icons::FileCode, Header ? Palette::Blue : Rgb(0xA585FF)};
            }
            if (Language == "CMake")
            {
                return {Icons::FileCode, Palette::Green};
            }
            return {Icons::FileText, Palette::Muted};
        }
    }

    void Workbench::DrawTree(const std::filesystem::path& Directory)
    {
        auto Found = Listings.find(Directory);
        if (Found == Listings.end())
        {
            Found = Listings.emplace(Directory, ListDirectory(Directory)).first;
        }
        // References into a map stay valid while deeper folders are added.
        const std::vector<DirectoryEntry>& Entries = Found->second;
        const Document* Shown = GetCurrent();
        for (const DirectoryEntry& Entry : Entries)
        {
            const std::string Name = Entry.Path.filename().string();
            // The repository's own data is not part of the project.
            if (Name == ".git")
            {
                continue;
            }
            ImGui::PushID(Name.c_str());
            ImGuiTreeNodeFlags Flags = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_FramePadding;
            if (!Entry.IsDirectory)
            {
                Flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
                if (Shown && Shown->GetPath() == Entry.Path)
                {
                    Flags |= ImGuiTreeNodeFlags_Selected;
                }
            }
            const bool Expanded = ImGui::TreeNodeEx("##Node", Flags);
            const bool Clicked = ImGui::IsItemClicked();
            const FileStyle Style = Entry.IsDirectory ? FileStyle{Icons::Folder, Palette::Amber}
                                                      : StyleOf(Entry.Path);
            ImGui::SameLine(0.0f, 2.0f);
            if (!Entry.IsDirectory && DetectLanguage(Entry.Path) == "C++")
            {
                const ImVec2 At = ImGui::GetCursorScreenPos();
                DrawCppBadge(At.x, At.y + (ImGui::GetTextLineHeight() - BadgeSize) * 0.5f);
                ImGui::Dummy(ImVec2(BadgeSize, ImGui::GetTextLineHeight()));
            }
            else
            {
                ImGui::PushStyleColor(ImGuiCol_Text, Style.Color);
                ImGui::TextUnformatted(Style.Icon);
                ImGui::PopStyleColor();
            }
            ImGui::SameLine(0.0f, 7.0f);
            ImGui::TextUnformatted(Name.c_str());
            if (Entry.IsDirectory && Expanded)
            {
                DrawTree(Entry.Path);
                ImGui::TreePop();
            }
            else if (!Entry.IsDirectory && Clicked)
            {
                OpenFile(Entry.Path);
            }
            ImGui::PopID();
        }
    }

    void Workbench::DrawExplorer()
    {
        const float Footer = 44.0f;
        if (!Folder.empty())
        {
            // Actions on the imported folder.
            ImGui::PushStyleColor(ImGuiCol_Button, 0);
            ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), ImGui::GetWindowContentRegionMax().x - 108.0f));
            if (ImGui::Button(Icons::Plus)) { NewDocument(); }
            ImGui::SetItemTooltip("New file");
            ImGui::SameLine(0.0f, 2.0f);
            if (ImGui::Button(Icons::FolderPlus)) { Ask(Dialog::NewFolder); }
            ImGui::SetItemTooltip("New folder");
            ImGui::SameLine(0.0f, 2.0f);
            if (ImGui::Button(Icons::Refresh)) { Listings.clear(); }
            ImGui::SetItemTooltip("Refresh");
            ImGui::PopStyleColor();
        }
        ImGui::BeginChild("Tree", ImVec2(0.0f, -Footer), ImGuiChildFlags_None,
                          ImGuiWindowFlags_HorizontalScrollbar);
        if (Folder.empty())
        {
            ImGui::TextWrapped("No folder imported.");
            ImGui::TextDisabled("Import one to browse its files.");
        }
        else
        {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 3.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 2.0f));
            const std::string Name = std::string(Icons::FolderOpen) + "  " + Folder.filename().string();
            if (ImGui::TreeNodeEx(Name.c_str(),
                                  ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth |
                                      ImGuiTreeNodeFlags_FramePadding))
            {
                DrawTree(Folder);
                ImGui::TreePop();
            }
            ImGui::PopStyleVar(2);
        }
        ImGui::EndChild();
        ImGui::PushStyleColor(ImGuiCol_Button, Palette::AccentSoft);
        if (ImGui::Button((std::string(Icons::Import) + "  Import Folder").c_str(), ImVec2(-1.0f, 34.0f)))
        {
            ImportFolder();
        }
        ImGui::PopStyleColor();
    }

    void Workbench::DrawSearch()
    {
        if (Folder.empty())
        {
            ImGui::TextWrapped("Import a folder to search it.");
            return;
        }
        ImGui::SetNextItemWidth(-1.0f);
        bool Start = ImGui::InputTextWithHint("##Query", "Search in folder", SearchQuery.data(), SearchQuery.size(),
                                              ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::Checkbox("Match case", &SearchCaseSensitive);
        ImGui::SameLine();
        Start = ImGui::Button("Search") || Start;
        if (Start)
        {
            Matches = Navigation::SearchFiles(Folder, SearchQuery.data(), SearchCaseSensitive);
            Searched = true;
        }
        if (!Searched)
        {
            return;
        }
        ImGui::TextDisabled("%zu match(es)", Matches.size());
        ImGui::BeginChild("Matches", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);
        std::optional<std::size_t> Chosen;
        for (std::size_t Index = 0; Index < Matches.size(); ++Index)
        {
            const Navigation::FileMatch& Match = Matches[Index];
            if (Index == 0 || Matches[Index - 1].Path != Match.Path)
            {
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(Palette::Blue), "%s",
                                   Match.Path.lexically_relative(Folder).string().c_str());
            }
            ImGui::PushID(static_cast<int>(Index));
            const std::string Label = std::to_string(Match.Line + 1) + ":  " + Match.Preview;
            if (ImGui::Selectable(Label.c_str()))
            {
                Chosen = Index;
            }
            ImGui::PopID();
        }
        ImGui::EndChild();
        if (Chosen)
        {
            OpenAt(Matches[*Chosen].Path, Matches[*Chosen].Line, Matches[*Chosen].Column);
        }
    }

    void Workbench::DrawSettings()
    {
        ConfigurationStore& Store = App.GetConfiguration();
        const EditorSettings Settings = EditorSettings::From(Store);
        int TabSize = static_cast<int>(Settings.TabSize);
        bool Spaces = Settings.InsertSpaces;
        bool Numbers = Settings.ShowLineNumbers;
        ImGui::TextUnformatted("Tab size");
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::SliderInt("##TabSize", &TabSize, 1, 16))
        {
            Store.Set("Editor.TabSize", std::to_string(TabSize));
        }
        if (ImGui::Checkbox("Insert spaces", &Spaces))
        {
            Store.Set("Editor.InsertSpaces", Spaces ? "true" : "false");
        }
        if (ImGui::Checkbox("Line numbers", &Numbers))
        {
            Store.Set("Editor.ShowLineNumbers", Numbers ? "true" : "false");
        }
        ImGui::Spacing();
        ImGui::TextWrapped("These settings last until Quoin closes.");
    }

    void Workbench::DrawSide()
    {
        const char* Name = "Project###Side";
        switch (View)
        {
        case Activity::Explorer: break;
        case Activity::Search: Name = "Search###Side"; break;
        case Activity::SourceControl: Name = "Source Control###Side"; break;
        case Activity::Build: Name = "Build###Side"; break;
        case Activity::Run: Name = "Run###Side"; break;
        case Activity::Extensions: Name = "Extensions###Side"; break;
        case Activity::Settings: Name = "Settings###Side"; break;
        }
        if (!BeginPanel(Panel::Side, Name))
        {
            return;
        }
        switch (View)
        {
        case Activity::Explorer: DrawExplorer(); break;
        case Activity::Search: DrawSearch(); break;
        case Activity::SourceControl:
            if (Branch.empty())
            {
                ImGui::TextWrapped("The imported folder is not in a Git repository.");
            }
            else
            {
                ImGui::Text("%s  %s", Icons::Branch, Branch.c_str());
            }
            ImGui::TextWrapped("Git operations are not implemented yet.");
            break;
        case Activity::Build:
            ImGui::TextWrapped("Configures and builds the CMake project with the profile in the toolbar.");
            if (ImGui::Button("Build", ImVec2(-1.0f, 0.0f))) { StartBuild(); }
            if (ImGui::Button("Stop", ImVec2(-1.0f, 0.0f))) { Builder.Stop(); }
            break;
        case Activity::Run:
            ImGui::TextWrapped("%s", RunLine.empty() ? "No run command set." : RunLine.c_str());
            if (ImGui::Button("Set Command...", ImVec2(-1.0f, 0.0f))) { Ask(Dialog::RunCommand, 0, RunLine); }
            if (ImGui::Button("Run", ImVec2(-1.0f, 0.0f))) { RunProgram(); }
            break;
        case Activity::Extensions: ImGui::TextWrapped("Extensions are not implemented yet."); break;
        case Activity::Settings: DrawSettings(); break;
        }
        EndPanel();
    }
}
