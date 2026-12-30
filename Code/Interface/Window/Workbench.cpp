#include <PCH/PCH.h>
#include <Interface/Window/Icons.h>
#include <Interface/Window/Workbench.h>

#include <External/External.h>

#include <imgui.h>
#include <imgui_internal.h>

namespace Quoin
{
    namespace
    {
        constexpr float TitleHeight = 38.0f;
        constexpr float ToolbarHeight = 48.0f;
        constexpr float StatusHeight = 28.0f;
        constexpr float ActivityWidth = 76.0f;
        constexpr ImGuiWindowFlags ChromeFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking |
                                                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                                                 ImGuiWindowFlags_NoBringToFrontOnFocus |
                                                 ImGuiWindowFlags_NoScrollWithMouse;

        // A fixed strip of the window, given relative to the main viewport.
        void BeginStrip(const char* Name, ImVec2 Offset, ImVec2 Size, ImVec2 Padding, ImGuiWindowFlags Extra = 0)
        {
            const ImGuiViewport* Screen = ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(ImVec2(Screen->Pos.x + Offset.x, Screen->Pos.y + Offset.y));
            ImGui::SetNextWindowSize(Size);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Padding);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_WindowBg, Palette::Background);
            ImGui::PushStyleColor(ImGuiCol_MenuBarBg, Palette::Background);
            ImGui::Begin(Name, nullptr, ChromeFlags | Extra);
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(3);
        }

        // A flat button holding an icon, with a tooltip.
        bool IconButton(const char* Icon, const char* Tip, bool Enabled = true, ImU32 Color = Palette::Text)
        {
            ImGui::PushID(Tip);
            ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32_BLACK_TRANS);
            ImGui::PushStyleColor(ImGuiCol_Text, Enabled ? Color : Palette::Muted);
            const bool Pressed = ImGui::Button(Icon, ImVec2(34.0f, 32.0f));
            ImGui::PopStyleColor(2);
            ImGui::PopID();
            if (ImGui::IsItemHovered())
            {
                ImGui::SetTooltip("%s", Tip);
            }
            return Pressed && Enabled;
        }

        void Separator()
        {
            ImGui::SameLine(0.0f, 10.0f);
            const ImVec2 At = ImGui::GetCursorScreenPos();
            ImGui::GetWindowDrawList()->AddLine(ImVec2(At.x, At.y + 6.0f), ImVec2(At.x, At.y + 26.0f),
                                                Palette::Border);
            ImGui::SameLine(0.0f, 11.0f);
        }

        // Paints over the square corners of a panel and outlines it.
        void DrawPanelEdge(ImDrawList& Canvas, ImVec2 Low, ImVec2 High, bool Focused)
        {
            constexpr float Radius = 9.0f;
            constexpr float Half = IM_PI * 0.5f;
            const std::array<ImVec2, 4> Corners{Low, ImVec2(High.x, Low.y), High, ImVec2(Low.x, High.y)};
            const std::array<ImVec2, 4> Inward{ImVec2(1, 1), ImVec2(-1, 1), ImVec2(-1, -1), ImVec2(1, -1)};
            Canvas.PushClipRect(Low, High, false);
            for (int Index = 0; Index < 4; ++Index)
            {
                const ImVec2 Centre(Corners[Index].x + Inward[Index].x * Radius,
                                    Corners[Index].y + Inward[Index].y * Radius);
                const float Start = IM_PI + static_cast<float>(Index) * Half;
                Canvas.PathLineTo(Corners[Index]);
                Canvas.PathArcTo(Centre, Radius, Start + Half, Start, 8);
                Canvas.PathFillConcave(Palette::Background);
            }
            Canvas.AddRect(Low, High, Focused ? Palette::Edge : Palette::Border, Radius);
            Canvas.PopClipRect();
        }
    }

    Workbench::Workbench(Application& InApp, EditorWindow& InWindow)
        : App(InApp), Window(InWindow), Documents(InApp.GetEvents(), Storage)
    {
        Visible.fill(true);
    }

    bool Workbench::OpenInitial(const std::filesystem::path& Path)
    {
        std::error_code Error;
        if (Path.empty())
        {
            NewDocument();
            return true;
        }
        if (std::filesystem::is_directory(Path, Error))
        {
            SetFolder(std::filesystem::absolute(Path, Error));
            return true;
        }
        if (std::filesystem::status(Path, Error).type() == std::filesystem::file_type::not_found)
        {
            Document& Added = Documents.New(std::filesystem::absolute(Path, Error));
            Current = Added.GetId();
            SelectTab = Current;
            return true;
        }
        // Never replace an existing but unreadable file with an empty one.
        return OpenFile(std::filesystem::absolute(Path, Error));
    }

    std::string Workbench::GetTitle()
    {
        const Document* Shown = GetCurrent();
        if (!Shown)
        {
            return "Quoin";
        }
        const std::string Name = Shown->GetPath().empty() ? "Untitled" : Shown->GetPath().filename().string();
        return Name + (Shown->IsModified() ? " * - Quoin" : " - Quoin");
    }

    void Workbench::NewDocument()
    {
        Current = Documents.New().GetId();
        SelectTab = Current;
        Text.Focus();
    }

    bool Workbench::OpenFile(const std::filesystem::path& Path)
    {
        const Document* Opened = Documents.Open(Path);
        if (!Opened)
        {
            Message = "Cannot open " + Path.filename().string();
            return false;
        }
        // An untouched empty document makes way for the first real one.
        for (const DocumentId Id : Documents.GetIds())
        {
            Document* Other = Documents.Find(Id);
            if (Id != Opened->GetId() && Other->GetPath().empty() && !Other->IsModified() &&
                Other->GetEditor().GetBuffer().GetText().empty())
            {
                Discard(Id);
            }
        }
        Current = Opened->GetId();
        SelectTab = Current;
        Visible[static_cast<std::size_t>(Panel::Editor)] = true;
        Message.clear();
        Text.Focus();
        return true;
    }

    void Workbench::OpenAt(const std::filesystem::path& Path, std::size_t Line, std::size_t Column)
    {
        if (!OpenFile(Path))
        {
            return;
        }
        if (Document* Shown = GetCurrent())
        {
            Shown->GetEditor().SetCursor({Line, Column});
            Items[Current].View.Reveal = true;
        }
    }

    void Workbench::SetFolder(const std::filesystem::path& Directory)
    {
        std::filesystem::path Chosen = Directory.lexically_normal();
        if (!Chosen.has_filename())
        {
            Chosen = Chosen.parent_path();
        }
        std::error_code Error;
        if (!std::filesystem::is_directory(Chosen, Error))
        {
            Message = "Not a folder: " + Directory.string();
            return;
        }
        Builder.Stop();
        Builder.Clear();
        Folder = Chosen;
        Workspace& Space = App.GetWorkspace();
        Space.Close();
        Space.Open(Folder.has_filename() ? Folder.filename().string() : Folder.string());
        Space.AddProject(Folder);
        Terminal.SetDirectory(Folder);
        Branch = ReadGitBranch(Folder);
        Listings.clear();
        Matches.clear();
        Searched = false;
        Message.clear();
        View = Activity::Explorer;
    }

    void Workbench::ImportFolder()
    {
        Chooser.Show();
    }

    void Workbench::Save(DocumentId Id)
    {
        const Document* Target = Documents.Find(Id);
        if (!Target)
        {
            return;
        }
        if (Target->GetPath().empty())
        {
            Ask(Dialog::SaveAs, Id, Folder.empty() ? std::string() : (Folder / "").string());
        }
        else if (Documents.Save(Id))
        {
            AfterSave(Id);
        }
        else if (Documents.HasExternalChange(Id))
        {
            DialogPath = Target->GetPath();
            Ask(Dialog::Overwrite, Id);
        }
        else
        {
            Message = "Could not save " + Target->GetPath().filename().string();
            Exiting = false;
        }
    }

    void Workbench::SaveAs(DocumentId Id, const std::filesystem::path& Path, bool Overwrite)
    {
        std::error_code Error;
        const std::filesystem::path Full = std::filesystem::absolute(Path, Error);
        if (Documents.SaveAs(Id, Full, Overwrite))
        {
            AfterSave(Id);
        }
        else if (!Overwrite && std::filesystem::is_regular_file(Full, Error))
        {
            DialogPath = Full;
            Ask(Dialog::Overwrite, Id);
        }
        else
        {
            Message = "Could not save " + Full.string();
            Exiting = false;
        }
    }

    void Workbench::AfterSave(DocumentId Id)
    {
        Message = "Saved";
        Listings.clear();
        DetailsPath.clear();
        if (const Document* Saved = Documents.Find(Id))
        {
            // The name, and so the language, may have changed.
            Item& State = Items[Id];
            State.View.Language = &Languages.Find(Saved->GetPath());
            State.View.Highlighting = HighlightCache{};
            State.Analysed.reset();
        }
        if (Exiting)
        {
            Discard(Id);
            ContinueExit();
        }
        else if (DialogSubject == Id && std::exchange(DialogSubject, 0) != 0 && DialogText[0] == 'C')
        {
            Discard(Id);
        }
    }

    void Workbench::CloseDocument(DocumentId Id)
    {
        const Document* Target = Documents.Find(Id);
        if (!Target)
        {
            return;
        }
        if (Target->IsModified())
        {
            SelectTab = Id;
            Current = Id;
            Ask(Dialog::ConfirmClose, Id);
        }
        else
        {
            Discard(Id);
        }
    }

    void Workbench::Discard(DocumentId Id)
    {
        Documents.Close(Id, true);
        Diagnostics.Clear(Id);
        Items.erase(Id);
        if (Current == Id)
        {
            const std::vector<DocumentId> Ids = Documents.GetIds();
            Current = Ids.empty() ? 0 : Ids.back();
            SelectTab = Current;
        }
        Text.Focus();
    }

    void Workbench::RequestExit()
    {
        Exiting = true;
        ContinueExit();
    }

    void Workbench::ContinueExit()
    {
        for (const DocumentId Id : Documents.GetIds())
        {
            if (Documents.Find(Id)->IsModified())
            {
                Current = Id;
                SelectTab = Id;
                Ask(Dialog::ConfirmClose, Id);
                return;
            }
        }
        Exit = true;
    }

    void Workbench::StartBuild()
    {
        if (Folder.empty())
        {
            Message = "Import a folder before building";
            return;
        }
        Visible[static_cast<std::size_t>(Panel::Output)] = true;
        ImGui::SetWindowFocus("###Output");
        Builder.Start(Folder, Profile);
    }

    void Workbench::RunProgram()
    {
        if (RunLine.empty())
        {
            Ask(Dialog::RunCommand);
            return;
        }
        Visible[static_cast<std::size_t>(Panel::Terminal)] = true;
        ImGui::SetWindowFocus("###Terminal");
        Terminal.Run(RunLine);
    }

    void Workbench::Stop()
    {
        Builder.Stop();
        Terminal.Interrupt();
    }

    void Workbench::Edit(std::string_view Command)
    {
        if (Document* Shown = GetCurrent())
        {
            Text.Execute(Command, *Shown);
        }
    }

    void Workbench::Ask(Dialog Which, DocumentId Subject, std::string Value)
    {
        Open = Which;
        DialogSubject = Subject;
        DialogText.fill('\0');
        Value.copy(DialogText.data(), DialogText.size() - 1);
        DialogAppeared = true;
    }

    std::size_t Workbench::CountProblems() const
    {
        std::size_t Count = Builder.GetMessages().size();
        for (const auto& [Id, State] : Items)
        {
            Count += State.Checks.size();
        }
        return Count;
    }

    // Brings each document's diagnostics and symbols up to date with its text.
    void Workbench::Analyse()
    {
        const bool Rebuilt = Builder.Pump();
        for (const DocumentId Id : Documents.GetIds())
        {
            Document& Target = *Documents.Find(Id);
            Item& State = Items[Id];
            if (!State.View.Language)
            {
                State.View.Language = &Languages.Find(Target.GetPath());
            }
            const std::size_t Revision = Target.GetEditor().GetRevision();
            if (State.Analysed == Revision && !Rebuilt)
            {
                continue;
            }
            State.Analysed = Revision;
            State.Checks = State.View.Language->Check(Target.GetEditor().GetBuffer());
            State.Symbols = State.View.Language->FindSymbols(Target.GetEditor().GetBuffer());
            std::vector<Diagnostic> All = State.Checks;
            for (const CompilerMessage& Found : Builder.GetMessages())
            {
                if (Found.File == Target.GetPath().lexically_normal() && Found.Line > 0)
                {
                    const TextPosition At{Found.Line - 1, Found.Column > 0 ? Found.Column - 1 : 0};
                    All.push_back({Found.IsError ? DiagnosticSeverity::Error : DiagnosticSeverity::Warning,
                                   {At, At}, Found.Text});
                }
            }
            Diagnostics.Set(Id, std::move(All));
        }
    }

    void Workbench::Poll()
    {
        Terminal.Pump();
        std::filesystem::path Chosen;
        switch (Chooser.Poll(Chosen))
        {
        case FolderDialog::Status::Chosen: SetFolder(Chosen); break;
        case FolderDialog::Status::Unavailable: Ask(Dialog::ImportFolder); break;
        default: break;
        }

        const auto Now = std::chrono::steady_clock::now();
        if (Now - LastPoll < std::chrono::seconds(2))
        {
            return;
        }
        LastPoll = Now;
        Listings.clear();
        DetailsPath.clear();
        Branch = Folder.empty() ? std::string() : ReadGitBranch(Folder);
        if (Open != Dialog::None)
        {
            return;
        }
        for (const DocumentId Id : Documents.GetIds())
        {
            if (Documents.HasExternalChange(Id))
            {
                SelectTab = Id;
                Current = Id;
                Ask(Dialog::External, Id);
                return;
            }
        }
    }

    void Workbench::HandleShortcuts()
    {
        if (Open != Dialog::None)
        {
            return;
        }
        const auto Pressed = [](ImGuiKeyChord Chord) { return ImGui::IsKeyChordPressed(Chord); };
        if (Pressed(ImGuiMod_Ctrl | ImGuiKey_N)) { NewDocument(); }
        if (Pressed(ImGuiMod_Ctrl | ImGuiKey_O)) { Ask(Dialog::OpenFile, 0, Folder.empty() ? "" : (Folder / "").string()); }
        if (Pressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_O)) { ImportFolder(); }
        if (Pressed(ImGuiMod_Ctrl | ImGuiKey_S) && Current != 0) { Save(Current); }
        if (Pressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S) && Current != 0)
        {
            const std::filesystem::path Path = GetCurrent()->GetPath();
            Ask(Dialog::SaveAs, Current, Path.string());
        }
        if (Pressed(ImGuiMod_Ctrl | ImGuiKey_W) && Current != 0) { CloseDocument(Current); }
        if ((Pressed(ImGuiMod_Ctrl | ImGuiKey_F) || Pressed(ImGuiMod_Ctrl | ImGuiKey_H)) && Current != 0)
        {
            Text.ShowFind();
        }
        if (Pressed(ImGuiMod_Ctrl | ImGuiKey_G) && Current != 0) { Ask(Dialog::GoToLine); }
        if (Pressed(ImGuiMod_Ctrl | ImGuiKey_B)) { StartBuild(); }
        if (Pressed(ImGuiKey_F5)) { RunProgram(); }
    }

    void Workbench::DrawTitleBar()
    {
        const float Width = ImGui::GetMainViewport()->Size.x;
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.0f, (TitleHeight - UiFontSize) * 0.5f));
        BeginStrip("##TitleBar", ImVec2(0, 0), ImVec2(Width, TitleHeight), ImVec2(12.0f, 0.0f),
                   ImGuiWindowFlags_MenuBar);
        float MenuEnd = 0.0f;
        if (ImGui::BeginMenuBar())
        {
            ImDrawList* Canvas = ImGui::GetWindowDrawList();
            const ImVec2 At = ImGui::GetCursorScreenPos();
            const float Top = ImGui::GetWindowPos().y + 8.0f;
            Canvas->AddRectFilled(ImVec2(At.x, Top), ImVec2(At.x + 22.0f, Top + 22.0f), Palette::Accent, 6.0f);
            const ImVec2 Letter = ImGui::CalcTextSize("Q");
            Canvas->AddText(ImVec2(At.x + 11.0f - Letter.x * 0.5f, Top + 11.0f - Letter.y * 0.5f),
                            Palette::Text, "Q");
            ImGui::Dummy(ImVec2(28.0f, 22.0f));
            ImGui::PushFont(Window.GetFonts().Bold, UiFontSize);
            ImGui::TextUnformatted("Quoin");
            ImGui::PopFont();
            ImGui::Dummy(ImVec2(14.0f, 1.0f));

            const bool HasDocument = Current != 0;
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.0f, 6.0f));
            const auto Menu = [](const char* Name) { return ImGui::BeginMenu(Name); };
            if (Menu("File"))
            {
                if (ImGui::MenuItem("New File", "Ctrl+N")) { NewDocument(); }
                if (ImGui::MenuItem("Open File...", "Ctrl+O"))
                {
                    Ask(Dialog::OpenFile, 0, Folder.empty() ? "" : (Folder / "").string());
                }
                if (ImGui::MenuItem("Import Folder...", "Ctrl+Shift+O")) { ImportFolder(); }
                ImGui::Separator();
                if (ImGui::MenuItem("Save", "Ctrl+S", false, HasDocument)) { Save(Current); }
                if (ImGui::MenuItem("Save As...", "Ctrl+Shift+S", false, HasDocument))
                {
                    Ask(Dialog::SaveAs, Current, GetCurrent()->GetPath().string());
                }
                if (ImGui::MenuItem("Close File", "Ctrl+W", false, HasDocument)) { CloseDocument(Current); }
                ImGui::Separator();
                if (ImGui::MenuItem("Exit")) { RequestExit(); }
                ImGui::EndMenu();
            }
            if (Menu("Edit"))
            {
                const Document* Shown = GetCurrent();
                const bool CanUndo = Shown && Shown->GetEditor().CanUndo();
                const bool CanRedo = Shown && Shown->GetEditor().CanRedo();
                if (ImGui::MenuItem("Undo", "Ctrl+Z", false, CanUndo)) { Edit("Editor.Undo"); }
                if (ImGui::MenuItem("Redo", "Ctrl+Y", false, CanRedo)) { Edit("Editor.Redo"); }
                ImGui::Separator();
                if (ImGui::MenuItem("Cut", "Ctrl+X", false, HasDocument)) { Edit("Editor.Cut"); }
                if (ImGui::MenuItem("Copy", "Ctrl+C", false, HasDocument)) { Edit("Editor.Copy"); }
                if (ImGui::MenuItem("Paste", "Ctrl+V", false, HasDocument)) { Edit("Editor.Paste"); }
                if (ImGui::MenuItem("Select All", "Ctrl+A", false, HasDocument)) { Edit("Editor.SelectAll"); }
                ImGui::Separator();
                if (ImGui::MenuItem("Find and Replace", "Ctrl+F", false, HasDocument)) { Text.ShowFind(); }
                if (ImGui::MenuItem("Go to Line...", "Ctrl+G", false, HasDocument)) { Ask(Dialog::GoToLine); }
                if (ImGui::MenuItem("Complete Word", "Ctrl+Space", false, HasDocument))
                {
                    Text.RequestCompletion();
                    Text.Focus();
                }
                ImGui::EndMenu();
            }
            if (Menu("View"))
            {
                const std::array<const char*, static_cast<std::size_t>(Panel::Count)> Names{
                    "Side Panel", "Editor", "Outline", "Properties", "Terminal", "Output", "Problems",
                    "Debug Console"};
                for (std::size_t Index = 0; Index < Names.size(); ++Index)
                {
                    ImGui::MenuItem(Names[Index], nullptr, &Visible[Index]);
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Reset Layout")) { ResetLayout = true; }
                ImGui::EndMenu();
            }
            if (Menu("Project"))
            {
                if (ImGui::MenuItem("Import Folder...")) { ImportFolder(); }
                if (ImGui::MenuItem("Refresh", nullptr, false, !Folder.empty())) { LastPoll = {}; }
                ImGui::EndMenu();
            }
            if (Menu("Build"))
            {
                if (ImGui::MenuItem("Build", "Ctrl+B", false, !Builder.IsRunning())) { StartBuild(); }
                if (ImGui::MenuItem("Run", "F5")) { RunProgram(); }
                if (ImGui::MenuItem("Set Run Command...")) { Ask(Dialog::RunCommand, 0, RunLine); }
                if (ImGui::MenuItem("Stop")) { Stop(); }
                ImGui::EndMenu();
            }
            if (Menu("Debug"))
            {
                ImGui::MenuItem("Debugging is not implemented yet", nullptr, false, false);
                ImGui::EndMenu();
            }
            if (Menu("Tools"))
            {
                if (ImGui::MenuItem("Settings"))
                {
                    View = Activity::Settings;
                    Visible[static_cast<std::size_t>(Panel::Side)] = true;
                }
                ImGui::MenuItem("Extensions are not implemented yet", nullptr, false, false);
                ImGui::EndMenu();
            }
            if (Menu("Help"))
            {
                ImGui::MenuItem("Quoin 0.1.0", nullptr, false, false);
                ImGui::EndMenu();
            }
            ImGui::PopStyleVar();
            MenuEnd = ImGui::GetCursorScreenPos().x - ImGui::GetWindowPos().x;

            // The window buttons take the place of the system's.
            constexpr float Button = 46.0f;
            ImGui::SetCursorPosX(Width - Button * 3.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
            ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32_BLACK_TRANS);
            const ImVec2 Size(Button, TitleHeight - 4.0f);
            if (ImGui::Button(Icons::Minimize, Size)) { Window.Minimize(); }
            if (ImGui::Button(Window.IsMaximized() ? Icons::Restore : Icons::Maximize, Size))
            {
                Window.ToggleMaximize();
            }
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Palette::Red);
            if (ImGui::Button(Icons::Close, Size)) { RequestExit(); }
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar();
            ImGui::EndMenuBar();
        }
        const float ButtonsStart = Width - 138.0f;

        Window.SetDragArea(MenuEnd, ButtonsStart, TitleHeight);
        ImGui::End();
        ImGui::PopStyleVar();
    }

    void Workbench::DrawToolbar()
    {
        const float Width = ImGui::GetMainViewport()->Size.x;
        BeginStrip("##Toolbar", ImVec2(0, TitleHeight), ImVec2(Width, ToolbarHeight), ImVec2(10.0f, 8.0f));
        const Document* Shown = GetCurrent();
        if (IconButton(Icons::Import, "Import folder")) { ImportFolder(); }
        ImGui::SameLine();
        if (IconButton(Icons::FolderPlus, "New folder", !Folder.empty())) { Ask(Dialog::NewFolder); }
        ImGui::SameLine();
        if (IconButton(Icons::FilePlus, "New file")) { NewDocument(); }
        ImGui::SameLine();
        if (IconButton(Icons::Save, "Save", Current != 0)) { Save(Current); }
        Separator();
        if (IconButton(Icons::Undo, "Undo", Shown && Shown->GetEditor().CanUndo())) { Edit("Editor.Undo"); }
        ImGui::SameLine();
        if (IconButton(Icons::Redo, "Redo", Shown && Shown->GetEditor().CanRedo())) { Edit("Editor.Redo"); }
        Separator();
        if (IconButton(Icons::Play, "Run (F5)", true, Palette::Green)) { RunProgram(); }
        ImGui::SameLine();
        if (IconButton(Icons::Stop, "Stop", true, Palette::Red)) { Stop(); }
        ImGui::SameLine();
        IconButton(Icons::Bug, "Debugging is not implemented yet", false);
        ImGui::SameLine();
        if (IconButton(Icons::Build, "Build (Ctrl+B)", !Builder.IsRunning())) { StartBuild(); }
        Separator();
        if (IconButton(Icons::Search, "Search in folder"))
        {
            View = Activity::Search;
            Visible[static_cast<std::size_t>(Panel::Side)] = true;
        }

        ImGui::SameLine();
        ImGui::SetCursorPosX(Width - 464.0f);
        ImGui::PushStyleColor(ImGuiCol_Button, Palette::Accent);
        if (ImGui::Button((std::string("Run  ") + Icons::Play).c_str(), ImVec2(96.0f, 32.0f))) { RunProgram(); }
        ImGui::SameLine(0.0f, 1.0f);
        if (ImGui::Button(Icons::ChevronDown, ImVec2(30.0f, 32.0f))) { Ask(Dialog::RunCommand, 0, RunLine); }
        ImGui::PopStyleColor();
        ImGui::SameLine(0.0f, 14.0f);
        ImGui::SetNextItemWidth(150.0f);
        if (ImGui::BeginCombo("##Profile", GetBuildProfileName(Profile).data()))
        {
            for (std::size_t Index = 0; Index < BuildProfileNames.size(); ++Index)
            {
                if (ImGui::Selectable(BuildProfileNames[Index].data(), static_cast<std::size_t>(Profile) == Index))
                {
                    Profile = static_cast<BuildProfile>(Index);
                }
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine(0.0f, 14.0f);
        if (IconButton(Icons::Settings, "Settings"))
        {
            View = Activity::Settings;
            Visible[static_cast<std::size_t>(Panel::Side)] = true;
        }
        ImGui::SameLine();
        IconButton(Icons::Moon, "Other themes are not implemented yet", false);
        ImGui::SameLine();
        IconButton(Icons::Account, "Accounts are not implemented yet", false);
        ImGui::End();
    }

    void Workbench::DrawActivityBar()
    {
        const float Height = ImGui::GetMainViewport()->Size.y - TitleHeight - ToolbarHeight - StatusHeight;
        BeginStrip("##Activity", ImVec2(0, TitleHeight + ToolbarHeight), ImVec2(ActivityWidth, Height),
                   ImVec2(6.0f, 6.0f));
        struct Entry { Activity Which; const char* Icon; const char* Name; };
        const std::array<Entry, 7> Entries{{{Activity::Explorer, Icons::Files, "Explorer"},
                                            {Activity::Search, Icons::Search, "Search"},
                                            {Activity::SourceControl, Icons::Branch, "Source\nControl"},
                                            {Activity::Build, Icons::Build, "Build"},
                                            {Activity::Run, Icons::Play, "Run"},
                                            {Activity::Extensions, Icons::Extensions, "Extensions"},
                                            {Activity::Settings, Icons::Settings, "Settings"}}};
        ImDrawList* Canvas = ImGui::GetWindowDrawList();
        ImFont* Font = Window.GetFonts().Ui;
        for (const Entry& Each : Entries)
        {
            const bool Selected = View == Each.Which && Visible[static_cast<std::size_t>(Panel::Side)];
            const ImVec2 At = ImGui::GetCursorScreenPos();
            const ImVec2 Size(ActivityWidth - 12.0f, std::string_view(Each.Name).find('\n') == std::string_view::npos
                                                         ? 58.0f : 72.0f);
            ImGui::PushID(Each.Name);
            if (ImGui::InvisibleButton("##Entry", Size))
            {
                View = Each.Which;
                Visible[static_cast<std::size_t>(Panel::Side)] = true;
            }
            ImGui::PopID();
            const bool Hovered = ImGui::IsItemHovered();
            const ImVec2 High(At.x + Size.x, At.y + Size.y);
            if (Selected || Hovered)
            {
                Canvas->AddRectFilled(At, High, Selected ? Palette::AccentSoft : Palette::Raised, 9.0f);
            }
            if (Selected)
            {
                Canvas->AddRect(At, High, Palette::Edge, 9.0f);
            }
            const ImU32 Color = Selected ? Palette::Text : Palette::Muted;
            const ImVec2 IconSize = Font->CalcTextSizeA(21.0f, FLT_MAX, 0.0f, Each.Icon);
            Canvas->AddText(Font, 21.0f, ImVec2(At.x + (Size.x - IconSize.x) * 0.5f, At.y + 8.0f), Color, Each.Icon);
            std::string_view Name = Each.Name;
            float Y = At.y + 34.0f;
            while (!Name.empty())
            {
                const std::string Line(Name.substr(0, Name.find('\n')));
                Name.remove_prefix(std::min(Name.size(), Line.size() + 1));
                const ImVec2 LineSize = Font->CalcTextSizeA(12.0f, FLT_MAX, 0.0f, Line.c_str());
                Canvas->AddText(Font, 12.0f, ImVec2(At.x + (Size.x - LineSize.x) * 0.5f, Y), Color, Line.c_str());
                Y += 14.0f;
            }
        }
        ImGui::End();
    }

    void Workbench::DrawStatusBar()
    {
        const ImGuiViewport* Screen = ImGui::GetMainViewport();
        BeginStrip("##Status", ImVec2(0, Screen->Size.y - StatusHeight), ImVec2(Screen->Size.x, StatusHeight),
                   ImVec2(14.0f, 6.0f));
        if (!Branch.empty())
        {
            ImGui::Text("%s  %s", Icons::Branch, Branch.c_str());
            ImGui::SameLine(0.0f, 24.0f);
        }
        const std::size_t Problems = CountProblems();
        if (Problems == 0)
        {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(Palette::Green), "%s  No issues", Icons::Success);
        }
        else
        {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(Palette::Amber), "%s  %zu %s", Icons::Warning,
                               Problems, Problems == 1 ? "issue" : "issues");
        }
        if (!Message.empty())
        {
            ImGui::SameLine(0.0f, 24.0f);
            ImGui::TextDisabled("%s", Message.c_str());
        }
        if (const Document* Shown = GetCurrent())
        {
            const TextEditor& Editor = Shown->GetEditor();
            const TextPosition Cursor = Editor.GetCursor();
            const EditorSettings Settings = EditorSettings::From(App.GetConfiguration());
            const std::size_t Column = Utf8::CountCharacters(Editor.GetBuffer().GetLine(Cursor.Line), Cursor.Column);
            const std::string Right = "Ln " + std::to_string(Cursor.Line + 1) + ", Col " +
                                      std::to_string(Column + 1) + "      " +
                                      (Settings.InsertSpaces ? "Spaces: " : "Tab Size: ") +
                                      std::to_string(Settings.TabSize) + "      UTF-8      " +
                                      (Shown->GetLineEnding() == LineEnding::CrLf ? "CRLF" : "LF") + "      " +
                                      std::string(Languages.Find(Shown->GetPath()).GetName());
            ImGui::SameLine();
            ImGui::SetCursorPosX(Screen->Size.x - ImGui::CalcTextSize(Right.c_str()).x - 52.0f);
            ImGui::TextUnformatted(Right.c_str());
            ImGui::SameLine(0.0f, 18.0f);
            ImGui::TextDisabled("%s", Icons::Bell);
            ImGui::SetItemTooltip("Notifications are not implemented yet");
        }
        ImGui::End();
    }

    bool Workbench::BeginPanel(Panel Which, const char* Name)
    {
        bool& Shown = Visible[static_cast<std::size_t>(Which)];
        ImGuiWindowClass Class;
        if (Which == Panel::Editor)
        {
            Class.DockNodeFlagsOverrideSet = ImGuiDockNodeFlags_AutoHideTabBar;
        }
        ImGui::SetNextWindowClass(&Class);
        if (ImGui::Begin(Name, &Shown, ImGuiWindowFlags_NoCollapse))
        {
            return true;
        }
        ImGui::End();
        return false;
    }

    void Workbench::EndPanel()
    {
        const ImGuiWindow* Frame = ImGui::GetCurrentWindow();
        const ImGuiDockNode* Node = Frame->DockNode;
        const ImVec2 Low = Node ? Node->Pos : Frame->Pos;
        const ImVec2 Size = Node ? Node->Size : Frame->Size;
        const bool Focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows);
        DrawPanelEdge(*ImGui::GetWindowDrawList(), Low, ImVec2(Low.x + Size.x, Low.y + Size.y), Focused);
        ImGui::End();
    }

    void Workbench::DrawDockSpace()
    {
        const ImGuiViewport* Screen = ImGui::GetMainViewport();
        const ImVec2 Size(Screen->Size.x - ActivityWidth - 6.0f,
                          Screen->Size.y - TitleHeight - ToolbarHeight - StatusHeight);
        BeginStrip("##Dock", ImVec2(ActivityWidth, TitleHeight + ToolbarHeight), Size, ImVec2(0.0f, 0.0f),
                   ImGuiWindowFlags_NoBackground);
        const ImGuiID Root = ImGui::GetID("Workbench");
        if (std::exchange(ResetLayout, false))
        {
            Visible.fill(true);
            ImGui::DockBuilderRemoveNode(Root);
            ImGui::DockBuilderAddNode(Root, ImGuiDockNodeFlags_DockSpace);
            ImGui::DockBuilderSetNodeSize(Root, Size);
            ImGuiID Centre = Root;
            const ImGuiID Left = ImGui::DockBuilderSplitNode(Centre, ImGuiDir_Left, 0.18f, nullptr, &Centre);
            ImGuiID Right = ImGui::DockBuilderSplitNode(Centre, ImGuiDir_Right, 0.23f, nullptr, &Centre);
            const ImGuiID Bottom = ImGui::DockBuilderSplitNode(Centre, ImGuiDir_Down, 0.28f, nullptr, &Centre);
            const ImGuiID Lower = ImGui::DockBuilderSplitNode(Right, ImGuiDir_Down, 0.42f, nullptr, &Right);
            ImGui::DockBuilderDockWindow("###Side", Left);
            ImGui::DockBuilderDockWindow("###Editor", Centre);
            ImGui::DockBuilderDockWindow("###Outline", Right);
            ImGui::DockBuilderDockWindow("###Properties", Lower);
            ImGui::DockBuilderDockWindow("###Terminal", Bottom);
            ImGui::DockBuilderDockWindow("###Output", Bottom);
            ImGui::DockBuilderDockWindow("###Problems", Bottom);
            ImGui::DockBuilderDockWindow("###DebugConsole", Bottom);
            ImGui::DockBuilderFinish(Root);
            Frames = 0;
        }
        // The splitters take the border colour; make them plain gaps.
        ImGui::PushStyleColor(ImGuiCol_Border, Palette::Background);
        ImGui::DockSpace(Root, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_NoCloseButton);
        ImGui::PopStyleColor();
        ImGui::End();
    }

    void Workbench::DrawDialog()
    {
        if (Open == Dialog::None)
        {
            return;
        }
        const char* Name = "Question###Dialog";
        switch (Open)
        {
        case Dialog::OpenFile: Name = "Open File###Dialog"; break;
        case Dialog::ImportFolder: Name = "Import Folder###Dialog"; break;
        case Dialog::NewFolder: Name = "New Folder###Dialog"; break;
        case Dialog::SaveAs: Name = "Save As###Dialog"; break;
        case Dialog::GoToLine: Name = "Go to Line###Dialog"; break;
        case Dialog::RunCommand: Name = "Run Command###Dialog"; break;
        case Dialog::Overwrite: Name = "Replace File?###Dialog"; break;
        case Dialog::ConfirmClose: Name = "Unsaved Changes###Dialog"; break;
        case Dialog::External: Name = "File Changed on Disk###Dialog"; break;
        case Dialog::None: break;
        }
        if (!ImGui::IsPopupOpen("###Dialog"))
        {
            ImGui::OpenPopup("###Dialog");
        }
        const ImVec2 Centre = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(Centre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(520.0f, 0.0f));
        if (!ImGui::BeginPopupModal(Name, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            return;
        }

        const Dialog Shown = Open;
        const DocumentId Subject = DialogSubject;
        const Document* Target = Documents.Find(Subject);
        const std::string File = !Target || Target->GetPath().empty() ? "Untitled"
                                                                      : Target->GetPath().filename().string();
        const bool Escaped = ImGui::IsKeyPressed(ImGuiKey_Escape, false);
        bool Done = false;
        // Closes this dialog before acting, so the action may ask another.
        const auto Finish = [&]
        {
            Done = true;
            Open = Dialog::None;
            Text.Focus();
        };
        const auto Cancel = [&]
        {
            Finish();
            Exiting = false;
            DialogSubject = 0;
        };

        const bool Typed = Shown == Dialog::OpenFile || Shown == Dialog::ImportFolder || Shown == Dialog::SaveAs ||
                           Shown == Dialog::NewFolder ||
                           Shown == Dialog::GoToLine || Shown == Dialog::RunCommand;
        if (Typed)
        {
            if (std::exchange(DialogAppeared, false))
            {
                ImGui::SetKeyboardFocusHere();
            }
            ImGui::SetNextItemWidth(-1.0f);
            const char* Hint = Shown == Dialog::GoToLine ? "Line number"
                               : Shown == Dialog::RunCommand ? "Command to run in the terminal"
                               : Shown == Dialog::NewFolder ? "Name of the new folder"
                                                             : "Path";
            const bool Entered = ImGui::InputTextWithHint("##Value", Hint, DialogText.data(), DialogText.size(),
                                                          ImGuiInputTextFlags_EnterReturnsTrue);
            const std::string Value = DialogText.data();
            if ((ImGui::Button("OK", ImVec2(100.0f, 0.0f)) || Entered) && !Value.empty())
            {
                Finish();
                if (Shown == Dialog::OpenFile) { OpenFile(Value); }
                else if (Shown == Dialog::ImportFolder) { SetFolder(Value); }
                else if (Shown == Dialog::NewFolder)
                {
                    std::error_code Error;
                    const bool Made = std::filesystem::create_directories(Folder / Value, Error);
                    Message = Made ? "Folder created" : "Could not create " + Value;
                    Listings.clear();
                }
                else if (Shown == Dialog::SaveAs) { SaveAs(Subject, Value, false); }
                else if (Shown == Dialog::RunCommand)
                {
                    RunLine = Value;
                    RunProgram();
                }
                else if (Document* Editing = GetCurrent())
                {
                    Navigation::GoToLine(Editing->GetEditor(), std::strtoull(Value.c_str(), nullptr, 10));
                }
            }
            ImGui::SameLine();
            if (!Done && (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f)) || Escaped))
            {
                Cancel();
            }
        }
        else if (Shown == Dialog::ConfirmClose)
        {
            ImGui::Text("Save the changes to %s?", File.c_str());
            if (ImGui::Button("Save", ImVec2(100.0f, 0.0f)))
            {
                Finish();
                // Remembers that a close follows the save.
                DialogText[0] = 'C';
                DialogSubject = Subject;
                Save(Subject);
            }
            ImGui::SameLine();
            if (!Done && ImGui::Button("Discard", ImVec2(100.0f, 0.0f)))
            {
                Finish();
                Discard(Subject);
                if (Exiting)
                {
                    ContinueExit();
                }
            }
            ImGui::SameLine();
            if (!Done && (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f)) || Escaped))
            {
                Cancel();
            }
        }
        else if (Shown == Dialog::Overwrite)
        {
            ImGui::TextWrapped("%s already exists or was changed by another program. Replace it?",
                               DialogPath.filename().string().c_str());
            if (ImGui::Button("Replace", ImVec2(100.0f, 0.0f)))
            {
                Finish();
                SaveAs(Subject, DialogPath, true);
            }
            ImGui::SameLine();
            if (!Done && (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f)) || Escaped))
            {
                Cancel();
            }
        }
        else
        {
            ImGui::TextWrapped("%s was changed or removed by another program.", File.c_str());
            if (Target && Target->IsModified())
            {
                ImGui::TextDisabled("Reloading discards your unsaved changes.");
            }
            if (ImGui::Button("Reload", ImVec2(100.0f, 0.0f)))
            {
                Finish();
                if (Documents.Reload(Subject))
                {
                    Items.erase(Subject);
                }
                else
                {
                    Documents.AcknowledgeExternalChange(Subject);
                    Message = "Could not reload " + File;
                }
            }
            ImGui::SameLine();
            if (!Done && (ImGui::Button("Keep Mine", ImVec2(100.0f, 0.0f)) || Escaped))
            {
                Finish();
                Documents.AcknowledgeExternalChange(Subject);
            }
        }
        if (Done)
        {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    void Workbench::Draw(bool CloseRequested)
    {
        Poll();
        Analyse();
        if (CloseRequested && Open == Dialog::None)
        {
            RequestExit();
        }
        HandleShortcuts();
        DrawTitleBar();
        DrawToolbar();
        DrawActivityBar();
        DrawStatusBar();
        DrawDockSpace();

        DrawSide();
        DrawEditorArea();
        DrawOutline();
        DrawProperties();
        if (BeginPanel(Panel::Terminal, (std::string(Icons::Terminal) + "  Terminal###Terminal").c_str()))
        {
            Terminal.Draw(Window.GetFonts());
            EndPanel();
        }
        if (BeginPanel(Panel::Output, (std::string(Icons::Output) + "  Output###Output").c_str()))
        {
            Builder.Draw(Window.GetFonts());
            EndPanel();
        }
        DrawProblems();
        if (BeginPanel(Panel::DebugConsole, (std::string(Icons::Bug) + "  Debug Console###DebugConsole").c_str()))
        {
            ImGui::TextDisabled("Debugging is not implemented yet.");
            EndPanel();
        }

        // The terminal is the bottom panel shown first; then typing goes to the editor.
        if (Frames < 3)
        {
            if (++Frames == 2)
            {
                ImGui::SetWindowFocus("###Terminal");
            }
            else if (Frames == 3)
            {
                Text.Focus();
            }
        }
        DrawDialog();

        // The window has no system frame, so it draws its own edge.
        const ImGuiViewport* Screen = ImGui::GetMainViewport();
        ImGui::GetForegroundDrawList()->AddRect(
            Screen->Pos, ImVec2(Screen->Pos.x + Screen->Size.x, Screen->Pos.y + Screen->Size.y), Palette::Edge);
    }
}
