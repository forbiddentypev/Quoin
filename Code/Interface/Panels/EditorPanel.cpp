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

        constexpr std::array<std::pair<ImGuiKey, EditorKey>, 24> KeyMap{{
            {ImGuiKey_A, EditorKey::A}, {ImGuiKey_W, EditorKey::W}, {ImGuiKey_B, EditorKey::B}, {ImGuiKey_C, EditorKey::C}, {ImGuiKey_F, EditorKey::F},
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

        // Moves X past Line[From, To), aligning tabs to stops measured from Origin.
        float Advance(float X, float Origin, const std::string& Line, std::size_t From, std::size_t To,
                      float TabWidth)
        {
            while (From < To)
            {
                const std::size_t Tab = Line.find('\t', From);
                const std::size_t End = std::min(To, Tab == std::string::npos ? To : Tab);
                if (End > From)
                {
                    X += ImGui::CalcTextSize(Line.data() + From, Line.data() + End).x;
                }
                if (End < To)
                {
                    X = Origin + (std::floor((X - Origin) / TabWidth + 0.001f) + 1.0f) * TabWidth;
                }
                From = End + 1;
            }
            return X;
        }

        std::size_t ColumnAt(const std::string& Line, float Offset, float TabWidth)
        {
            float Left = 0.0f;
            for (std::size_t Column = 0; Column < Line.size();)
            {
                const std::size_t Next = Utf8::NextCharacter(Line, Column);
                const float Right = Advance(Left, 0.0f, Line, Column, Next, TabWidth);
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
            case TokenType::Keyword: return Rgb(0x58A6FF);
            case TokenType::Type: return Rgb(0x4EC9B0);
            case TokenType::Number: return Rgb(0xB5CEA8);
            case TokenType::String: return Rgb(0xF5A742);
            case TokenType::Comment: return Rgb(0x4CAF50);
            case TokenType::Preprocessor: return Rgb(0xC586C0);
            default: return Palette::Text;
            }
        }

        ImU32 SeverityColor(DiagnosticSeverity Severity)
        {
            switch (Severity)
            {
            case DiagnosticSeverity::Error: return Palette::Red;
            case DiagnosticSeverity::Warning: return Palette::Amber;
            default: return Palette::Blue;
            }
        }
    }

    EditorPanel::EditorPanel()
        : SystemClipboard(std::make_unique<SystemClipboardAccess>()),
          Completion(std::make_unique<CompletionSession>())
    {
        RegisterEditingCommands(Commands);
    }

    void EditorPanel::ShowFind() noexcept
    {
        Finding = true;
        FocusFind = true;
    }

    void EditorPanel::Execute(std::string_view Command, Document& Target)
    {
        CommandContext Context{Target.GetEditor(), *SystemClipboard};
        Commands.Execute(Command, Context);
        FocusText = true;
    }

    void EditorPanel::DrawFind(Document& Target, EditorViewState& View)
    {
        if (!Finding)
        {
            return;
        }
        TextEditor& Editor = Target.GetEditor();
        const auto Close = [&]
        {
            Finding = false;
            FocusText = true;
            SkipKeys = true;
        };
        if (FocusFind)
        {
            ImGui::SetKeyboardFocusHere();
            FocusFind = false;
        }
        const float FieldWidth = std::max(120.0f, ImGui::GetContentRegionAvail().x - 380.0f);
        ImGui::SetNextItemWidth(FieldWidth);
        if (ImGui::InputTextWithHint("##Find", "Find", Query.data(), Query.size(),
                                     ImGuiInputTextFlags_EnterReturnsTrue))
        {
            Navigation::SelectNext(Editor, Query.data(), CaseSensitive);
            View.Reveal = true;
            FocusFind = true;
        }
        const bool Escaped = ImGui::IsKeyPressed(ImGuiKey_Escape, false);
        ImGui::SameLine();
        ImGui::Checkbox("Match case", &CaseSensitive);
        ImGui::SameLine();
        if (ImGui::Button("Previous"))
        {
            Navigation::SelectPrevious(Editor, Query.data(), CaseSensitive);
        }
        ImGui::SameLine();
        if (ImGui::Button("Next"))
        {
            Navigation::SelectNext(Editor, Query.data(), CaseSensitive);
        }
        ImGui::SetNextItemWidth(FieldWidth);
        ImGui::InputTextWithHint("##Replace", "Replace with", Replacement.data(), Replacement.size());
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
        if (ImGui::Button("Close") || Escaped)
        {
            Close();
        }
    }

    bool EditorPanel::HandleCompletionKeys(Document& Target)
    {
        const std::size_t Count = Completion->GetItems().size();
        if (Count == 0)
        {
            return false;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            Completion->Cancel();
            return true;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, true))
        {
            Completion->Select((Completion->GetSelected() + 1) % Count);
            return true;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, true))
        {
            Completion->Select((Completion->GetSelected() + Count - 1) % Count);
            return true;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_Tab, false))
        {
            Completion->Apply(Target.GetEditor());
            Completion->Cancel();
            return true;
        }
        return false;
    }

    void EditorPanel::HandleKeys(Document& Target, EditorViewState& View, const EditorSettings& Settings)
    {
        ImGuiIO& Io = ImGui::GetIO();
        if (Io.KeyCtrl && !Io.KeyAlt && ImGui::IsKeyPressed(ImGuiKey_Space, false))
        {
            WantsCompletion = true;
            return;
        }
        if (HandleCompletionKeys(Target))
        {
            return;
        }
        TextEditor& Editor = Target.GetEditor();
        const std::size_t Revision = Editor.GetRevision();
        const TextPosition Cursor = Editor.GetCursor();
        CommandContext Context{Editor, *SystemClipboard};
        for (const auto& [Key, Mapped] : KeyMap)
        {
            if (!Io.KeyAlt && ImGui::IsKeyPressed(Key, true))
            {
                Commands.Execute(Commands.FindBinding({Mapped, Io.KeyCtrl, Io.KeyShift}), Context);
            }
        }
        const bool Moved = Editor.GetCursor() != Cursor && Editor.GetRevision() == Revision;
        if (Moved)
        {
            Completion->Cancel();
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Tab, true) && !Io.KeyCtrl && !Io.KeyAlt)
        {
            const std::size_t Column = Utf8::VisualColumn(Editor.GetBuffer().GetLine(Editor.GetCursor().Line),
                                                          Editor.GetCursor().Column, Settings.TabSize);
            Editor.Insert(Settings.InsertSpaces
                              ? std::string(Settings.TabSize - Column % Settings.TabSize, ' ')
                              : std::string("\t"));
        }
        // Ctrl with Alt is AltGr, which types characters.
        if (!Io.KeyCtrl || Io.KeyAlt)
        {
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
        // Keep an open completion list in step with what is typed.
        if (Editor.GetRevision() != Revision && !Completion->GetItems().empty())
        {
            UpdateCompletion(Target, View);
        }
    }

    void EditorPanel::UpdateCompletion(Document& Target, EditorViewState& View)
    {
        Completion = std::make_unique<CompletionSession>();
        if (View.Language)
        {
            Completion->AddProvider(std::make_shared<WordCompletionProvider>(*View.Language));
            Completion->Request(Target.GetEditor());
        }
    }

    void EditorPanel::Draw(Document& Target, EditorViewState& View, const DiagnosticStore& Diagnostics,
                           const EditorSettings& Settings, const Fonts& Faces, bool AcceptInput)
    {
        DrawFind(Target, View);
        TextEditor& Editor = Target.GetEditor();
        Editor.SetTabSize(Settings.TabSize);

        if (FocusText && AcceptInput)
        {
            ImGui::SetNextWindowFocus();
            FocusText = false;
        }
        ImGui::PushID(static_cast<int>(Target.GetId()));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
        ImGui::BeginChild("Text", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None,
                          ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoNav |
                              ImGuiWindowFlags_NoMove);
        ImGui::PushFont(Faces.Code, CodeFontSize);

        const bool Focused = ImGui::IsWindowFocused() && AcceptInput;
        if (!std::exchange(SkipKeys, false) && Focused)
        {
            HandleKeys(Target, View, Settings);
        }
        if (std::exchange(WantsCompletion, false))
        {
            UpdateCompletion(Target, View);
        }

        const TextBuffer& Buffer = Editor.GetBuffer();
        const float LineHeight = std::floor(ImGui::GetTextLineHeight() * 1.35f);
        const float TextOffset = (LineHeight - ImGui::GetTextLineHeight()) * 0.5f;
        const float Space = ImGui::CalcTextSize(" ").x;
        const float TabWidth = Space * static_cast<float>(Settings.TabSize);
        const float Gutter = Settings.ShowLineNumbers
            ? ImGui::CalcTextSize(std::to_string(Buffer.GetLineCount()).c_str()).x + 52.0f
            : 18.0f;
        const ImVec2 Origin = ImGui::GetCursorScreenPos();

        const ImVec2 Mouse = ImGui::GetMousePos();
        const ImVec2 Corner = ImGui::GetWindowPos();
        const ImVec2 Size = ImGui::GetWindowSize();
        const float BarSize = ImGui::GetStyle().ScrollbarSize;
        const bool InText = AcceptInput && ImGui::IsWindowHovered() && Mouse.x < Corner.x + Size.x - BarSize &&
                            Mouse.y < Corner.y + Size.y - BarSize;
        if (InText)
        {
            ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);
        }
        const bool Clicked = InText && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
        Dragging = (Dragging || Clicked) && ImGui::IsMouseDown(ImGuiMouseButton_Left);
        if (Clicked || (Dragging && ImGui::IsMouseDragging(ImGuiMouseButton_Left)))
        {
            const float Row = std::max(0.0f, (Mouse.y - Origin.y) / LineHeight);
            const std::size_t Line = std::min(static_cast<std::size_t>(Row), Buffer.GetLineCount() - 1);
            const std::size_t Column = ColumnAt(Buffer.GetLine(Line), Mouse.x - Origin.x - Gutter, TabWidth);
            Editor.SetCursor({Line, Column}, !Clicked || ImGui::GetIO().KeyShift);
            if (Clicked && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            {
                Editor.Move(CursorMovement::WordRight);
                Editor.Move(CursorMovement::WordLeft, true);
            }
            Completion->Cancel();
        }

        const TextPosition Cursor = Editor.GetCursor();
        if (View.Reveal || Cursor != View.SeenCursor || Editor.GetRevision() != View.SeenRevision)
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
            const float Left = Advance(0.0f, 0.0f, Buffer.GetLine(Cursor.Line), 0, Cursor.Column, TabWidth);
            const float ViewWidth = Size.x - Gutter - BarSize - 24.0f;
            if (Left < ImGui::GetScrollX())
            {
                ImGui::SetScrollX(Left);
            }
            else if (Left > ImGui::GetScrollX() + ViewWidth)
            {
                ImGui::SetScrollX(Left - ViewWidth);
            }
            View.SeenCursor = Cursor;
            View.SeenRevision = Editor.GetRevision();
            View.Reveal = false;
        }

        ImDrawList* Canvas = ImGui::GetWindowDrawList();
        const TextRange Selection = Editor.GetSelection();
        ImVec2 CursorScreen(-1.0f, -1.0f);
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
                const float TextY = At.y + TextOffset;
                const auto XOf = [&](std::size_t Column)
                {
                    return Advance(TextX, TextX, Line, 0, Column, TabWidth);
                };
                const float LineEnd = XOf(Line.size());
                View.ContentWidth = std::max(View.ContentWidth, LineEnd - At.x + 40.0f);

                if (Number == Cursor.Line)
                {
                    const ImVec2 Far(Corner.x + Size.x - BarSize, At.y + LineHeight);
                    Canvas->AddRectFilled(ImVec2(Corner.x, At.y), Far, Rgb(0x6D5ACF, 34), 4.0f);
                    Canvas->AddRect(ImVec2(Corner.x, At.y), Far, Rgb(0x6D5ACF, 70), 4.0f);
                }

                // Indent guides.
                const std::size_t Indent = Line.find_first_not_of(" \t");
                if (Indent != std::string::npos)
                {
                    const std::size_t Depth = Utf8::VisualColumn(Line, Indent, Settings.TabSize) / Settings.TabSize;
                    for (std::size_t Level = 0; Level < Depth; ++Level)
                    {
                        const float X = TextX + static_cast<float>(Level) * TabWidth + 1.0f;
                        Canvas->AddLine(ImVec2(X, At.y), ImVec2(X, At.y + LineHeight), Palette::Border);
                    }
                }

                if (Editor.HasSelection() && Number >= Selection.Start.Line && Number <= Selection.End.Line)
                {
                    const std::size_t From = Number == Selection.Start.Line ? Selection.Start.Column : 0;
                    const std::size_t To = Number == Selection.End.Line ? Selection.End.Column : Line.size();
                    const float Extra = Number < Selection.End.Line ? Space : 0.0f;
                    Canvas->AddRectFilled(ImVec2(XOf(From), At.y), ImVec2(XOf(To) + Extra, At.y + LineHeight),
                                          ImGui::GetColorU32(ImGuiCol_TextSelectedBg));
                }

                if (Settings.ShowLineNumbers)
                {
                    const std::string Label = std::to_string(Number + 1);
                    Canvas->AddText(ImVec2(TextX - ImGui::CalcTextSize(Label.c_str()).x - 28.0f, TextY),
                                    Number == Cursor.Line ? Palette::Text : Palette::Muted, Label.c_str());
                }

                if (View.Language)
                {
                    float X = TextX;
                    std::size_t Done = 0;
                    for (const Token& Part : View.Highlighting.Highlight(Editor, *View.Language, Number))
                    {
                        X = Advance(X, TextX, Line, Done, Part.Start, TabWidth);
                        Done = Part.Start;
                        // Tabs are spacing, so each run between them is drawn.
                        const std::size_t End = Part.Start + Part.Length;
                        while (Done < End)
                        {
                            const std::size_t Stop = std::min(End, Line.find('\t', Done));
                            if (Stop > Done)
                            {
                                Canvas->AddText(ImVec2(X, TextY), TokenColor(Part.Type), Line.data() + Done,
                                                Line.data() + Stop);
                            }
                            const std::size_t Next = Stop < End ? Stop + 1 : End;
                            X = Advance(X, TextX, Line, Done, Next, TabWidth);
                            Done = Next;
                        }
                    }
                }

                const Diagnostic* Marker = Diagnostics.FindOnLine(Target.GetId(), Number);
                if (Marker)
                {
                    const ImU32 Color = SeverityColor(Marker->Severity);
                    Canvas->AddCircleFilled(ImVec2(At.x + 9.0f, At.y + LineHeight * 0.5f), 3.5f, Color);
                    Canvas->AddLine(ImVec2(TextX, At.y + LineHeight - 1.0f),
                                    ImVec2(std::max(LineEnd, TextX + 8.0f), At.y + LineHeight - 1.0f), Color);
                }

                if (Number == Cursor.Line)
                {
                    const float X = XOf(Cursor.Column);
                    CursorScreen = ImVec2(X, At.y + LineHeight);
                    if (Focused)
                    {
                        Canvas->AddLine(ImVec2(X, At.y + 2.0f), ImVec2(X, At.y + LineHeight - 2.0f),
                                        Palette::Text, 1.5f);
                    }
                }

                ImGui::Dummy(ImVec2(View.ContentWidth, LineHeight));
                if (Marker && ImGui::IsItemHovered())
                {
                    ImGui::SetTooltip("%s", Marker->Message.c_str());
                }
            }
        }
        ImGui::PopFont();
        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::PopID();

        const std::vector<CompletionItem>& Items = Completion->GetItems();
        if (!Items.empty() && CursorScreen.x >= 0.0f && AcceptInput)
        {
            ImGui::SetNextWindowPos(CursorScreen);
            ImGui::SetNextWindowSizeConstraints(ImVec2(260.0f, 0.0f), ImVec2(420.0f, 220.0f));
            ImGui::Begin("##Completion", nullptr,
                         ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                             ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav |
                             ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings);
            for (std::size_t Index = 0; Index < Items.size(); ++Index)
            {
                const bool Selected = Index == Completion->GetSelected();
                if (ImGui::Selectable(Items[Index].Label.c_str(), Selected))
                {
                    Completion->Select(Index);
                    Completion->Apply(Target.GetEditor());
                    FocusText = true;
                    break;
                }
                if (Selected)
                {
                    ImGui::SetScrollHereY();
                }
            }
            ImGui::End();
        }
    }
}
