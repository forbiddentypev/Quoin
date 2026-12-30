#include <PCH/PCH.h>
#include <Interface/Window/Theme.h>

#include <imgui.h>

namespace Quoin
{
    namespace
    {
        bool IsFile(const std::filesystem::path& Path)
        {
            std::error_code Error;
            return !Path.empty() && std::filesystem::is_regular_file(Path, Error);
        }

        void MergeFallbacks()
        {
            const std::array<std::filesystem::path, 6> Candidates{
                "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
                "/usr/share/fonts/truetype/noto/NotoSansSymbols2-Regular.ttf",
                "C:/Windows/Fonts/msyh.ttc",
                "C:/Windows/Fonts/seguisym.ttf",
                "/System/Library/Fonts/Supplemental/Arial Unicode.ttf"};
            ImFontConfig Config;
            Config.MergeMode = true;
            for (const std::filesystem::path& Candidate : Candidates)
            {
                if (IsFile(Candidate))
                {
                    ImGui::GetIO().Fonts->AddFontFromFileTTF(Candidate.string().c_str(), UiFontSize, &Config);
                }
            }
        }

        ImFont* Load(const std::filesystem::path& Path, float Size, const std::filesystem::path& IconFont)
        {
            ImFontAtlas& Atlas = *ImGui::GetIO().Fonts;
            // Text fonts may have private-use glyphs of their own, which would
            // hide the icons.
            static const ImWchar PrivateUse[] = {0xE000, 0xF8FF, 0};
            ImFontConfig Base;
            Base.GlyphExcludeRanges = PrivateUse;
            ImFont* Font = IsFile(Path) ? Atlas.AddFontFromFileTTF(Path.string().c_str(), Size, &Base) : nullptr;
            if (!Font)
            {
                Font = Atlas.AddFontDefault();
            }
            if (IsFile(IconFont))
            {
                ImFontConfig Config;
                Config.MergeMode = true;
                Config.GlyphOffset = ImVec2(0.0f, 2.5f);
                Atlas.AddFontFromFileTTF(IconFont.string().c_str(), Size, &Config);
            }
            MergeFallbacks();
            return Font;
        }
    }

    Fonts LoadFonts(const std::filesystem::path& FontDirectory, const std::filesystem::path& CodeFont)
    {
        const std::filesystem::path Icons = FontDirectory / "Lucide" / "lucide.ttf";
        Fonts Result;
        Result.Ui = Load(FontDirectory / "Inter" / "Inter-Regular.ttf", UiFontSize, Icons);
        Result.Bold = Load(FontDirectory / "Inter" / "Inter-SemiBold.ttf", UiFontSize, Icons);
        Result.Code = Load(IsFile(CodeFont) ? CodeFont
                                            : FontDirectory / "JetBrainsMono" / "JetBrainsMono-Regular.ttf",
                           CodeFontSize, {});
        return Result;
    }

    void DrawCppBadge(float X, float Y)
    {
        ImDrawList& Canvas = *ImGui::GetWindowDrawList();
        Canvas.AddRectFilled(ImVec2(X, Y), ImVec2(X + BadgeSize, Y + BadgeSize), Palette::Accent, 5.0f);
        ImFont* Font = ImGui::GetFont();
        const ImVec2 Size = Font->CalcTextSizeA(9.0f, FLT_MAX, 0.0f, "C++");
        Canvas.AddText(Font, 9.0f, ImVec2(X + (BadgeSize - Size.x) * 0.5f, Y + (BadgeSize - Size.y) * 0.5f),
                       Palette::Text, "C++");
    }

    void ApplyTheme()
    {
        ImGuiStyle& Style = ImGui::GetStyle();
        Style.WindowPadding = ImVec2(10.0f, 8.0f);
        Style.FramePadding = ImVec2(10.0f, 6.0f);
        Style.ItemSpacing = ImVec2(8.0f, 6.0f);
        Style.WindowRounding = 8.0f;
        Style.FrameRounding = 6.0f;
        Style.PopupRounding = 8.0f;
        Style.TabRounding = 6.0f;
        Style.GrabRounding = 6.0f;
        Style.ScrollbarSize = 11.0f;
        Style.ScrollbarRounding = 6.0f;
        Style.WindowBorderSize = 0.0f;
        Style.PopupBorderSize = 1.0f;
        Style.DockingSeparatorSize = 6.0f;
        Style.TabBarBorderSize = 1.0f;
        Style.WindowMenuButtonPosition = ImGuiDir_None;

        const auto Set = [&](ImGuiCol Index, std::uint32_t Color)
        {
            Style.Colors[Index] = ImGui::ColorConvertU32ToFloat4(Color);
        };
        Set(ImGuiCol_Text, Palette::Text);
        Set(ImGuiCol_TextDisabled, Palette::Muted);
        Set(ImGuiCol_WindowBg, Palette::Panel);
        Set(ImGuiCol_ChildBg, 0);
        Set(ImGuiCol_PopupBg, Palette::Panel);
        Set(ImGuiCol_Border, Palette::Border);
        Set(ImGuiCol_FrameBg, Palette::Raised);
        Set(ImGuiCol_FrameBgHovered, Palette::Border);
        Set(ImGuiCol_FrameBgActive, Palette::Border);
        Set(ImGuiCol_Button, Palette::Raised);
        Set(ImGuiCol_ButtonHovered, Palette::Border);
        Set(ImGuiCol_ButtonActive, Palette::Accent);
        Set(ImGuiCol_Header, Palette::AccentSoft);
        Set(ImGuiCol_HeaderHovered, Rgb(0x7C4DFF, 40));
        Set(ImGuiCol_HeaderActive, Palette::AccentSoft);
        Set(ImGuiCol_Separator, Palette::Background);
        Set(ImGuiCol_SeparatorHovered, Palette::Accent);
        Set(ImGuiCol_SeparatorActive, Palette::Accent);
        Set(ImGuiCol_TitleBg, Palette::Panel);
        Set(ImGuiCol_TitleBgActive, Palette::Panel);
        Set(ImGuiCol_Tab, Palette::Panel);
        Set(ImGuiCol_TabHovered, Palette::Border);
        Set(ImGuiCol_TabSelected, Palette::Raised);
        Set(ImGuiCol_TabSelectedOverline, Palette::Accent);
        Set(ImGuiCol_TabDimmed, Palette::Panel);
        Set(ImGuiCol_TabDimmedSelected, Palette::Raised);
        Set(ImGuiCol_TabDimmedSelectedOverline, Palette::Accent);
        Set(ImGuiCol_DockingPreview, Rgb(0x7C4DFF, 110));
        Set(ImGuiCol_DockingEmptyBg, Palette::Background);
        Set(ImGuiCol_ScrollbarBg, 0);
        Set(ImGuiCol_ScrollbarGrab, Palette::Border);
        Set(ImGuiCol_CheckMark, Palette::Accent);
        Set(ImGuiCol_TextSelectedBg, Rgb(0x7C4DFF, 110));
        Set(ImGuiCol_ModalWindowDimBg, Rgb(0x000000, 130));
    }
}
