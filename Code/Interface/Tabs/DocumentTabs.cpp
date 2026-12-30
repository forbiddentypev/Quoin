#include <PCH/PCH.h>
#include <Interface/Window/Icons.h>
#include <Interface/Window/Workbench.h>

#include <imgui.h>

namespace Quoin
{
    void Workbench::DrawEditorArea()
    {
        if (!BeginPanel(Panel::Editor, "Editor###Editor"))
        {
            return;
        }
        std::optional<DocumentId> Closing;
        bool Adding = false;
        const std::optional<DocumentId> Select = std::exchange(SelectTab, std::nullopt);
        if (ImGui::BeginTabBar("Documents", ImGuiTabBarFlags_Reorderable | ImGuiTabBarFlags_FittingPolicyScroll))
        {
            for (const DocumentId Id : Documents.GetIds())
            {
                const Document& Each = *Documents.Find(Id);
                const std::string Name = Each.GetPath().empty() ? "Untitled" : Each.GetPath().filename().string();
                const bool Cpp = DetectLanguage(Each.GetPath()) == "C++";
                // Spaces leave room for the badge drawn over the tab.
                const std::string Label = (Cpp ? std::string("      ") : std::string(Icons::FileCode) + "  ") + Name +
                                          "###Document" + std::to_string(Id);
                ImGuiTabItemFlags Flags = Each.IsModified() ? ImGuiTabItemFlags_UnsavedDocument : 0;
                if (Select == Id)
                {
                    Flags |= ImGuiTabItemFlags_SetSelected;
                }
                bool Keep = true;
                const bool Shown = ImGui::BeginTabItem(Label.c_str(), &Keep, Flags);
                const ImVec2 Low = ImGui::GetItemRectMin();
                const ImVec2 High = ImGui::GetItemRectMax();
                if (Cpp)
                {
                    DrawCppBadge(Low.x + 9.0f, Low.y + (High.y - Low.y - BadgeSize) * 0.5f);
                }
                if (Shown)
                {
                    // Until a requested tab is shown, the old one still draws.
                    if (!Select && Current != Id)
                    {
                        Current = Id;
                        Text.Focus();
                    }
                    ImGui::EndTabItem();
                }
                if (ImGui::IsItemHovered() && !Each.GetPath().empty())
                {
                    ImGui::SetTooltip("%s", Each.GetPath().string().c_str());
                }
                if (!Keep)
                {
                    Closing = Id;
                }
            }
            Adding = ImGui::TabItemButton(Icons::Plus, ImGuiTabItemFlags_Trailing);
            ImGui::EndTabBar();
        }

        if (Document* Shown = GetCurrent())
        {
            Text.Draw(*Shown, Items[Current].View, Diagnostics, EditorSettings::From(App.GetConfiguration()),
                      Window.GetFonts(), Open == Dialog::None);
        }
        else
        {
            ImGui::TextDisabled("No file open. Ctrl+N starts one; Ctrl+O opens one.");
        }
        EndPanel();

        if (Closing)
        {
            CloseDocument(*Closing);
        }
        if (Adding)
        {
            NewDocument();
        }
    }
}
