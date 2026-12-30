#include <PCH/PCH.h>
#include <Interface/Panels/EditorPanel.h>

#include <imgui.h>

namespace Quoin
{
    namespace
    {
        class SystemClipboardAccess : public Clipboard
        {
        public:
            std::string GetText() override
            {
                const char* Text = ImGui::GetClipboardText();
                return Text ? Text : "";
            }

            void SetText(std::string_view Text) override { ImGui::SetClipboardText(std::string(Text).c_str()); }
        };

        constexpr std::array<std::pair<ImGuiKey, EditorKey>, 22> KeyMap{{
            {ImGuiKey_A, EditorKey::A}, {ImGuiKey_C, EditorKey::C}, {ImGuiKey_F, EditorKey::F},
            {ImGuiKey_G, EditorKey::G}, {ImGuiKey_H, EditorKey::H}, {ImGuiKey_N, EditorKey::N},
            {ImGuiKey_O, EditorKey::O}, {ImGuiKey_S, EditorKey::S}, {ImGuiKey_V, EditorKey::V},
            {ImGuiKey_X, EditorKey::X}, {ImGuiKey_Y, EditorKey::Y}, {ImGuiKey_Z, EditorKey::Z},
            {ImGuiKey_LeftArrow, EditorKey::Left}, {ImGuiKey_RightArrow, EditorKey::Right},
            {ImGuiKey_UpArrow, EditorKey::Up}, {ImGuiKey_DownArrow, EditorKey::Down},
            {ImGuiKey_Home, EditorKey::Home}, {ImGuiKey_End, EditorKey::End},
            {ImGuiKey_Backspace, EditorKey::Backspace}, {ImGuiKey_Delete, EditorKey::Delete},
            {ImGuiKey_Enter, EditorKey::Enter}, {ImGuiKey_KeypadEnter, EditorKey::Enter},
        }};

        void AppendUtf8(std::string& Out, unsigned int Code)
        {
            const auto Put = [&](unsigned int Byte) { Out += static_cast<char>(Byte); };
            if (Code < 0x80)
            {
                Put(Code);
            }
            else if (Code < 0x800)
            {
                Put(0xC0 | (Code >> 6));
                Put(0x80 | (Code & 0x3F));
            }
            else if (Code < 0x10000)
            {
                Put(0xE0 | (Code >> 12));
                Put(0x80 | ((Code >> 6) & 0x3F));
                Put(0x80 | (Code & 0x3F));
            }
            else
            {
                Put(0xF0 | (Code >> 18));
                Put(0x80 | ((Code >> 12) & 0x3F));
                Put(0x80 | ((Code >> 6) & 0x3F));
                Put(0x80 | (Code & 0x3F));
            }
        }

        float Width(const std::string& Line, std::size_t From, std::size_t To)
        {
            return ImGui::CalcTextSize(Line.data() + From, Line.data() + To).x;
        }

        // Column whose boundary is closest to a horizontal offset.
        std::size_t ColumnAt(const std::string& Line, float Offset)
        {
            float Left = 0.0f;
            for (std::size_t Column = 0; Column < Line.size();)
            {
                const std::size_t Next = Utf8::NextBoundary(Line, Column);
                const float Right = Left + Width(Line, Column, Next);
                if (Offset < (Left + Right) * 0.5f)
                {
                    return Column;
                }
                Left = Right;
                Column = Next;
            }
            return Line.size();
        }

        ImU32 TokenColor(TokenType Type)
        {
            switch (Type)
            {
            case TokenType::Keyword: return IM_COL32(86, 156, 214, 255);
            case TokenType::Number: return IM_COL32(181, 206, 168, 255);
            case TokenType::String: return IM_COL32(206, 145, 120, 255);
            case TokenType::Comment: return IM_COL32(106, 153, 85, 255);
            default: return ImGui::GetColorU32(ImGuiCol_Text);
            }
        }

        ImU32 SeverityColor(DiagnosticSeverity Severity)
        {
            switch (Severity)
            {
            case DiagnosticSeverity::Error: return IM_COL32(240, 80, 80, 255);
            case DiagnosticSeverity::Warning: return IM_COL32(230, 180, 60, 255);
            default: return IM_COL32(90, 160, 240, 255);
            }
        }
    }

    EditorPanel::EditorPanel(DocumentManager& InDocuments, const DiagnosticStore& InDiagnostics,
                             const SyntaxHighlighter& InHighlighter, EditorSettings InSettings, DocumentId InCurrent)
        : Documents(InDocuments), Diagnostics(InDiagnostics), Highlighter(InHighlighter), Settings(InSettings),
          SystemClipboard(std::make_unique<SystemClipboardAccess>()), Current(InCurrent)
    {
        RegisterCommands();
    }

    void EditorPanel::RegisterCommands()
    {
        RegisterEditingCommands(Commands);
        const auto Add = [&](std::string_view Id, KeyChord Chord, std::function<void()> Run)
        {
            Commands.Register(std::string(Id), [Run = std::move(Run)](CommandContext&) { Run(); });
            Commands.Bind(Chord, Id);
        };
        Add("File.New", {EditorKey::N, true}, [this] { Request(Action::New); });
        Add("File.Open", {EditorKey::O, true}, [this] { Request(Action::Open); });
        Add("File.Save", {EditorKey::S, true}, [this] { Save(); });
        Add("File.SaveAs", {EditorKey::S, true, true}, [this]
        {
            Pending = Action::None;
            Show(Prompt::SaveAs);
        });
        Add("Search.Find", {EditorKey::F, true}, [this] { Show(Prompt::Find); });
        Commands.Bind({EditorKey::H, true}, "Search.Find");
        Add("Search.GoToLine", {EditorKey::G, true}, [this] { Show(Prompt::GoToLine); });
    }

    void EditorPanel::Draw(bool CloseRequested)
    {
        if (CloseRequested)
        {
            Request(Action::Exit);
        }

        const ImGuiViewport* Viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(Viewport->WorkPos);
        ImGui::SetNextWindowSize(Viewport->WorkSize);
        ImGui::Begin("Editor", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                            ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoSavedSettings);
        if (Document* Target = Documents.Find(Current))
        {
            DrawMenu(*Target);
        }
        // The menu may have switched documents.
        if (Document* Target = Documents.Find(Current))
        {
            DrawBar(*Target);
        }
        if (Document* Target = Documents.Find(Current))
        {
            DrawText(*Target);
        }
        // A key command may have closed the document that was just drawn.
        if (const Document* Target = Documents.Find(Current))
        {
            DrawStatus(*Target);
        }
        ImGui::End();
    }

    void EditorPanel::DrawMenu(Document& Target)
    {
        if (!ImGui::BeginMenuBar())
        {
            return;
        }
        CommandContext Context{Target.GetEditor(), *SystemClipboard};
        const auto Item = [&](const char* Label, const char* Shortcut, const char* Id)
        {
            if (ImGui::MenuItem(Label, Shortcut))
            {
                // The menu took focus. A command that opens a prompt overrides this.
                FocusText = true;
                Commands.Execute(Id, Context);
                // File commands may close Target, so nothing else may use it.
                return true;
            }
            return false;
        };
        if (ImGui::BeginMenu("File"))
        {
            if (!Item("New", "Ctrl+N", "File.New") && !Item("Open", "Ctrl+O", "File.Open") &&
                !Item("Save", "Ctrl+S", "File.Save"))
            {
                Item("Save As", "Ctrl+Shift+S", "File.SaveAs");
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Edit"))
        {
            Item("Undo", "Ctrl+Z", "Edit.Undo");
            Item("Redo", "Ctrl+Y", "Edit.Redo");
            Item("Cut", "Ctrl+X", "Edit.Cut");
            Item("Copy", "Ctrl+C", "Edit.Copy");
            Item("Paste", "Ctrl+V", "Edit.Paste");
            Item("Select All", "Ctrl+A", "Select.All");
            Item("Find and Replace", "Ctrl+F", "Search.Find");
            Item("Go to Line", "Ctrl+G", "Search.GoToLine");
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }

    void EditorPanel::Show(Prompt Wanted)
    {
        Active = Wanted;
        Message.clear();
        // Opening another prompt abandons an action that awaited an answer.
        if (Wanted != Prompt::Confirm && Wanted != Prompt::SaveAs)
        {
            Pending = Action::None;
        }
        FocusInput = true;
        FocusText = false;
        Input.fill('\0');
        if (Wanted == Prompt::SaveAs)
        {
            if (const Document* Target = Documents.Find(Current))
            {
                const std::string Path = Target->GetPath().string();
                std::copy_n(Path.begin(), std::min(Path.size(), Input.size() - 1), Input.begin());
            }
        }
    }

    void EditorPanel::DrawBar(Document& Target)
    {
        if (!Message.empty())
        {
            ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.4f, 1.0f), "%s", Message.c_str());
        }
        if (Active == Prompt::None)
        {
            return;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            Active = Prompt::None;
            Pending = Action::None;
            FocusText = true;
            Message.clear();
            return;
        }

        const auto Field = [&](const char* Label, char* Buffer, std::size_t Size)
        {
            if (FocusInput)
            {
                ImGui::SetKeyboardFocusHere();
                FocusInput = false;
            }
            ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.5f);
            return ImGui::InputText(Label, Buffer, Size, ImGuiInputTextFlags_EnterReturnsTrue);
        };
        const auto Dismiss = [&]
        {
            SkipKeys = true;
            Active = Prompt::None;
            FocusText = true;
        };

        TextEditor& Editor = Target.GetEditor();
        switch (Active)
        {
        case Prompt::Find:
        {
            if (Field("Find", Query.data(), Query.size()))
            {
                Navigation::SelectNext(Editor, Query.data(), CaseSensitive);
                Reveal = true;
                FocusInput = true;
            }
            ImGui::SameLine();
            ImGui::Checkbox("Match case", &CaseSensitive);
            ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.5f);
            ImGui::InputText("Replace with", Replacement.data(), Replacement.size());
            if (ImGui::Button("Previous"))
            {
                Navigation::SelectPrevious(Editor, Query.data(), CaseSensitive);
            }
            ImGui::SameLine();
            if (ImGui::Button("Next"))
            {
                Navigation::SelectNext(Editor, Query.data(), CaseSensitive);
            }
            ImGui::SameLine();
            if (ImGui::Button("Replace"))
            {
                Navigation::ReplaceAndFind(Editor, Query.data(), Replacement.data(), CaseSensitive);
            }
            ImGui::SameLine();
            if (ImGui::Button("Replace All"))
            {
                Navigation::ReplaceAll(Editor, Query.data(), Replacement.data(), CaseSensitive);
            }
            ImGui::SameLine();
            if (ImGui::Button("Close"))
            {
                Dismiss();
            }
            break;
        }
        case Prompt::GoToLine:
            if (Field("Line number", Input.data(), Input.size()))
            {
                std::size_t Line = 0;
                for (const char Digit : std::string_view(Input.data()))
                {
                    if (Digit < '0' || Digit > '9' || Line > 100000000)
                    {
                        break;
                    }
                    Line = Line * 10 + static_cast<std::size_t>(Digit - '0');
                }
                Navigation::GoToLine(Editor, Line);
                Dismiss();
            }
            break;
        case Prompt::Open:
            if (Field("Open file", Input.data(), Input.size()))
            {
                if (const Document* Opened = Documents.Open(Input.data()))
                {
                    Dismiss();
                    Switch(Opened->GetId());
                }
                else
                {
                    Message = "Cannot open " + std::string(Input.data());
                    FocusInput = true;
                }
            }
            break;
        case Prompt::SaveAs:
            if (Field("Save as", Input.data(), Input.size()))
            {
                if (Documents.SaveAs(Current, Input.data()))
                {
                    Message.clear();
                    Dismiss();
                    const Action Next = std::exchange(Pending, Action::None);
                    Perform(Next);
                }
                else
                {
                    Message = "Cannot save " + std::string(Input.data());
                    FocusInput = true;
                }
            }
            break;
        case Prompt::Confirm:
            ImGui::TextUnformatted("There are unsaved changes.");
            ImGui::SameLine();
            if (ImGui::Button("Save"))
            {
                Active = Prompt::None;
                if (Save())
                {
                    Perform(std::exchange(Pending, Action::None));
                }
            }
            else if (ImGui::SameLine(), ImGui::Button("Discard"))
            {
                Active = Prompt::None;
                Perform(std::exchange(Pending, Action::None));
            }
            else if (ImGui::SameLine(), ImGui::Button("Cancel"))
            {
                Pending = Action::None;
                Dismiss();
            }
            break;
        case Prompt::None:
            break;
        }
    }

    void EditorPanel::Request(Action Wanted)
    {
        const Document* Target = Documents.Find(Current);
        if (Target && Target->IsModified())
        {
            Pending = Wanted;
            Show(Prompt::Confirm);
            return;
        }
        Perform(Wanted);
    }

    // Unsaved changes have been saved or given up by the time this runs.
    void EditorPanel::Perform(Action Wanted)
    {
        FocusText = true;
        switch (Wanted)
        {
        case Action::New:
            Switch(Documents.New().GetId());
            break;
        case Action::Open:
            Show(Prompt::Open);
            break;
        case Action::Exit:
            Exit = true;
            break;
        case Action::None:
            break;
        }
    }

    void EditorPanel::Switch(DocumentId Next)
    {
        if (Next == Current)
        {
            return;
        }
        Documents.Close(Current, true);
        Current = Next;
        ContentWidth = 0.0f;
        Message.clear();
        Reveal = true;
    }

    bool EditorPanel::Save()
    {
        const Document* Target = Documents.Find(Current);
        if (Target && Target->GetPath().empty())
        {
            Show(Prompt::SaveAs);
            return false;
        }
        const bool Saved = Documents.Save(Current);
        Message = Saved ? "" : "Save failed. The changes are still in the editor.";
        if (!Saved)
        {
            Pending = Action::None;
        }
        return Saved;
    }

    void EditorPanel::HandleKeys(Document& Target, bool TextFocused)
    {
        ImGuiIO& Io = ImGui::GetIO();
        const DocumentId Before = Current;
        CommandContext Context{Target.GetEditor(), *SystemClipboard};

        for (const auto& [Key, Mapped] : KeyMap)
        {
            if (!ImGui::IsKeyPressed(Key, true))
            {
                continue;
            }
            const std::string_view Id = Commands.FindBinding({Mapped, Io.KeyCtrl, Io.KeyShift});
            // File and search shortcuts work even while a text field has focus.
            const bool Global = Id.starts_with("File.") || Id.starts_with("Search.");
            if (!Id.empty() && !Io.KeyAlt && (TextFocused || Global))
            {
                Commands.Execute(Id, Context);
                // Stop if the command replaced the document or moved focus away.
                if (Current != Before || Active == Prompt::Confirm || Global)
                {
                    return;
                }
            }
        }

        if (!TextFocused)
        {
            return;
        }
        TextEditor& Editor = Target.GetEditor();
        if (ImGui::IsKeyPressed(ImGuiKey_Tab, true) && !Io.KeyCtrl && !Io.KeyAlt)
        {
            Editor.Insert(Settings.InsertSpaces ? std::string(Settings.TabSize, ' ') : std::string("\t"));
        }
        // Ctrl with Alt is AltGr, which types characters.
        if (Io.KeyCtrl && !Io.KeyAlt)
        {
            return;
        }
        for (const ImWchar Character : Io.InputQueueCharacters)
        {
            if (Character >= 32 && Character != 127)
            {
                std::string Typed;
                AppendUtf8(Typed, static_cast<unsigned int>(Character));
                Editor.Insert(Typed);
            }
        }
    }

    void EditorPanel::DrawText(Document& Target)
    {
        if (FocusText)
        {
            ImGui::SetNextWindowFocus();
            FocusText = false;
        }
        const float StatusHeight = ImGui::GetFrameHeightWithSpacing();
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
        ImGui::BeginChild("Text", ImVec2(0.0f, -StatusHeight), ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoNav |
                              ImGuiWindowFlags_NoMove);

        const bool Focused = ImGui::IsWindowFocused();
        const DocumentId Drawn = Target.GetId();
        if (!std::exchange(SkipKeys, false))
        {
            HandleKeys(Target, Focused);
        }
        if (Current != Drawn)
        {
            // Target was closed by a command. Draw the new document next frame.
            ImGui::EndChild();
            ImGui::PopStyleVar();
            return;
        }

        TextEditor& Editor = Target.GetEditor();
        const TextBuffer& Buffer = Editor.GetBuffer();
        const float LineHeight = ImGui::GetTextLineHeight();
        const float Gutter = Settings.ShowLineNumbers
            ? ImGui::CalcTextSize(std::to_string(Buffer.GetLineCount()).c_str()).x + 24.0f
            : 12.0f;
        const ImVec2 Origin = ImGui::GetCursorScreenPos();

        // Mouse selection.
        if (ImGui::IsWindowHovered())
        {
            ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);
        }
        const ImVec2 Mouse = ImGui::GetMousePos();
        const ImVec2 Corner = ImGui::GetWindowPos();
        const ImVec2 Size = ImGui::GetWindowSize();
        const float BarSize = ImGui::GetStyle().ScrollbarSize;
        const bool InText = ImGui::IsWindowHovered() && Mouse.x < Corner.x + Size.x - BarSize &&
                            Mouse.y < Corner.y + Size.y - BarSize;
        const bool Clicked = InText && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
        Dragging = (Dragging || Clicked) && ImGui::IsMouseDown(ImGuiMouseButton_Left);
        if (Clicked || (Dragging && ImGui::IsMouseDragging(ImGuiMouseButton_Left)))
        {
            const float Row = std::max(0.0f, (Mouse.y - Origin.y) / LineHeight);
            const std::size_t Line = std::min(static_cast<std::size_t>(Row), Buffer.GetLineCount() - 1);
            const std::size_t Column = ColumnAt(Buffer.GetLine(Line), Mouse.x - Origin.x - Gutter);
            Editor.SetCursor({Line, Column}, !Clicked || ImGui::GetIO().KeyShift);
            if (Clicked && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            {
                Editor.Move(CursorMovement::WordRight);
                Editor.Move(CursorMovement::WordLeft, true);
            }
        }

        const TextPosition Cursor = Editor.GetCursor();
        if (Reveal || Cursor != SeenCursor || Editor.GetRevision() != SeenRevision)
        {
            const float Top = static_cast<float>(Cursor.Line) * LineHeight;
            const float ViewHeight = Size.y - BarSize - LineHeight;
            if (Top < ImGui::GetScrollY())
            {
                ImGui::SetScrollY(Top);
            }
            else if (Top + LineHeight > ImGui::GetScrollY() + ViewHeight)
            {
                ImGui::SetScrollY(Top + LineHeight - ViewHeight);
            }
            const float Left = Width(Buffer.GetLine(Cursor.Line), 0, Cursor.Column);
            const float ViewWidth = Size.x - Gutter - BarSize - 24.0f;
            if (Left < ImGui::GetScrollX())
            {
                ImGui::SetScrollX(Left);
            }
            else if (Left > ImGui::GetScrollX() + ViewWidth)
            {
                ImGui::SetScrollX(Left - ViewWidth);
            }
            SeenCursor = Cursor;
            SeenRevision = Editor.GetRevision();
            Reveal = false;
        }

        ImDrawList* Canvas = ImGui::GetWindowDrawList();
        const TextRange Selection = Editor.GetSelection();
        // Only the visible lines are measured and drawn.
        ImGuiListClipper Clipper;
        Clipper.Begin(static_cast<int>(Buffer.GetLineCount()), LineHeight);
        while (Clipper.Step())
        {
            for (int Index = Clipper.DisplayStart; Index < Clipper.DisplayEnd; ++Index)
            {
                const auto Number = static_cast<std::size_t>(Index);
                const std::string& Line = Buffer.GetLine(Number);
                const ImVec2 At = ImGui::GetCursorScreenPos();
                const float TextX = At.x + Gutter;
                const float LineWidth = Width(Line, 0, Line.size());
                ContentWidth = std::max(ContentWidth, Gutter + LineWidth + 24.0f);

                if (Editor.HasSelection() && Number >= Selection.Start.Line && Number <= Selection.End.Line)
                {
                    const std::size_t From = Number == Selection.Start.Line ? Selection.Start.Column : 0;
                    const std::size_t To = Number == Selection.End.Line ? Selection.End.Column : Line.size();
                    const float Extra = Number < Selection.End.Line ? 6.0f : 0.0f;
                    Canvas->AddRectFilled(ImVec2(TextX + Width(Line, 0, From), At.y),
                                          ImVec2(TextX + Width(Line, 0, To) + Extra, At.y + LineHeight),
                                          ImGui::GetColorU32(ImGuiCol_TextSelectedBg));
                }

                if (Settings.ShowLineNumbers)
                {
                    const std::string Label = std::to_string(Number + 1);
                    Canvas->AddText(ImVec2(TextX - ImGui::CalcTextSize(Label.c_str()).x - 12.0f, At.y),
                                    ImGui::GetColorU32(ImGuiCol_TextDisabled), Label.c_str());
                }

                int HighlightState = 0;
                for (const Token& Part : Highlighter.Highlight(Line, HighlightState))
                {
                    Canvas->AddText(ImVec2(TextX + Width(Line, 0, Part.Start), At.y), TokenColor(Part.Type),
                                    Line.data() + Part.Start, Line.data() + Part.Start + Part.Length);
                }

                const Diagnostic* Marker = Diagnostics.FindOnLine(Target.GetId(), Number);
                if (Marker)
                {
                    const ImU32 Color = SeverityColor(Marker->Severity);
                    Canvas->AddCircleFilled(ImVec2(At.x + 5.0f, At.y + LineHeight * 0.5f), 3.5f, Color);
                    Canvas->AddLine(ImVec2(TextX, At.y + LineHeight - 1.0f),
                                    ImVec2(TextX + std::max(LineWidth, 8.0f), At.y + LineHeight - 1.0f), Color);
                }

                if (Focused && Number == Cursor.Line)
                {
                    const float X = TextX + Width(Line, 0, Cursor.Column);
                    Canvas->AddLine(ImVec2(X, At.y), ImVec2(X, At.y + LineHeight),
                                    ImGui::GetColorU32(ImGuiCol_Text), 1.5f);
                }

                ImGui::Dummy(ImVec2(ContentWidth, LineHeight));
                if (Marker && ImGui::IsItemHovered())
                {
                    ImGui::SetTooltip("%s", Marker->Message.c_str());
                }
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();
    }

    void EditorPanel::DrawStatus(const Document& Target) const
    {
        const TextEditor& Editor = Target.GetEditor();
        const TextPosition Cursor = Editor.GetCursor();
        const std::size_t Column = Utf8::CountCharacters(Editor.GetBuffer().GetLine(Cursor.Line), Cursor.Column);
        const std::string Name = Target.GetPath().empty() ? "Untitled" : Target.GetPath().string();
        ImGui::Text("Ln %zu, Col %zu   %s   %s%s", Cursor.Line + 1, Column + 1,
                    Target.GetLineEnding() == LineEnding::CrLf ? "CRLF" : "LF", Name.c_str(),
                    Target.IsModified() ? "   (modified)" : "");
    }
}
