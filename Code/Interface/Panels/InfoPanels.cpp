#include <PCH/PCH.h>
#include <Interface/Window/Icons.h>
#include <Interface/Window/Workbench.h>

#include <imgui.h>

namespace Quoin
{
    namespace
    {
        std::string FormatSize(std::uintmax_t Bytes)
        {
            if (Bytes < 1024)
            {
                return std::to_string(Bytes) + " B";
            }
            const std::uintmax_t Tenths = Bytes * 10 / (Bytes < 1024 * 1024 ? 1024 : 1024 * 1024);
            return std::to_string(Tenths / 10) + "." + std::to_string(Tenths % 10) +
                   (Bytes < 1024 * 1024 ? " KB" : " MB");
        }
    }

    void Workbench::DrawOutline()
    {
        if (!BeginPanel(Panel::Outline, (std::string(Icons::Outline) + "  Outline###Outline").c_str()))
        {
            return;
        }
        Document* Shown = GetCurrent();
        const auto Found = Items.find(Current);
        if (!Shown || Found == Items.end() || Found->second.Symbols.empty())
        {
            ImGui::TextDisabled("No symbols.");
            EndPanel();
            return;
        }
        std::size_t Index = 0;
        for (const LanguageSymbol& Symbol : Found->second.Symbols)
        {
            ImGui::PushID(static_cast<int>(Index++));
            const float Indent = static_cast<float>(Symbol.Depth) * 18.0f;
            if (Indent > 0.0f)
            {
                ImGui::Indent(Indent);
            }
            const bool Type = Symbol.Kind == SymbolKind::Type;
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(Type ? Palette::Amber : Rgb(0xA585FF)), "%s",
                               Type ? Icons::Type : Icons::Function);
            ImGui::SameLine();
            if (ImGui::Selectable(Symbol.Name.c_str()))
            {
                Shown->GetEditor().SetCursor(Symbol.Position);
                Found->second.View.Reveal = true;
                Text.Focus();
            }
            if (Indent > 0.0f)
            {
                ImGui::Unindent(Indent);
            }
            ImGui::PopID();
        }
        EndPanel();
    }

    void Workbench::DrawProperties()
    {
        if (!BeginPanel(Panel::Properties, (std::string(Icons::Properties) + "  Properties###Properties").c_str()))
        {
            return;
        }
        const Document* Shown = GetCurrent();
        if (!Shown)
        {
            ImGui::TextDisabled("No file open.");
            EndPanel();
            return;
        }
        const std::filesystem::path& Path = Shown->GetPath();
        if (DetailsPath != Path || (!Path.empty() && DetailsPath.empty()))
        {
            DetailsPath = Path;
            Details = Path.empty() ? std::nullopt : GetFileDetails(Path);
        }
        if (ImGui::BeginTable("Details", 2, ImGuiTableFlags_SizingFixedFit))
        {
            const auto Row = [](const char* Name, const std::string& Value)
            {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", Name);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(Value.c_str());
            };
            Row("File", Path.empty() ? "Untitled" : Path.filename().string());
            Row("Size", Details ? FormatSize(Details->Size) : "Not saved");
            Row("Modified", Details ? Details->Modified : "Not saved");
            Row("Language", std::string(Languages.Find(Path).GetName()));
            ImGui::EndTable();
        }
        EndPanel();
    }

    void Workbench::DrawProblems()
    {
        const std::size_t Count = CountProblems();
        const std::string Name = std::string(Icons::Warning) + "  " +
                                 (Count == 0 ? std::string("Problems") : "Problems (" + std::to_string(Count) + ")") +
                                 "###Problems";
        if (!BeginPanel(Panel::Problems, Name.c_str()))
        {
            return;
        }
        if (Count == 0)
        {
            ImGui::TextDisabled("No problems found.");
            EndPanel();
            return;
        }
        std::optional<std::pair<std::filesystem::path, TextPosition>> Jump;
        std::optional<std::pair<DocumentId, TextPosition>> Move;
        int Index = 0;
        const auto Row = [&](bool Error, const std::string& Label)
        {
            ImGui::PushID(Index++);
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(Error ? Palette::Red : Palette::Amber), "%s",
                               Error ? Icons::Error : Icons::Warning);
            ImGui::SameLine();
            const bool Clicked = ImGui::Selectable(Label.c_str());
            ImGui::PopID();
            return Clicked;
        };
        for (const auto& [Id, State] : Items)
        {
            const Document* Each = Documents.Find(Id);
            if (!Each)
            {
                continue;
            }
            const std::string File = Each->GetPath().empty() ? "Untitled" : Each->GetPath().filename().string();
            for (const Diagnostic& Found : State.Checks)
            {
                const TextPosition At = Found.Range.Start;
                if (Row(Found.Severity == DiagnosticSeverity::Error,
                        File + ":" + std::to_string(At.Line + 1) + "  " + Found.Message))
                {
                    Move = {Id, At};
                }
            }
        }
        for (const CompilerMessage& Found : Builder.GetMessages())
        {
            if (Row(Found.IsError, Found.File.filename().string() + ":" + std::to_string(Found.Line) + "  " +
                                       Found.Text))
            {
                Jump = {Found.File, {Found.Line > 0 ? Found.Line - 1 : 0, Found.Column > 0 ? Found.Column - 1 : 0}};
            }
        }
        EndPanel();
        if (Jump)
        {
            OpenAt(Jump->first, Jump->second.Line, Jump->second.Column);
        }
        if (Move)
        {
            if (Document* Each = Documents.Find(Move->first))
            {
                Current = Move->first;
                SelectTab = Current;
                Each->GetEditor().SetCursor(Move->second);
                Items[Current].View.Reveal = true;
                Text.Focus();
            }
        }
    }
}
