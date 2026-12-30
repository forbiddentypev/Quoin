#pragma once

#include <PCH/PCH.h>

struct ImFont;

namespace Quoin
{
    // Colours as 0xAARRGGBB with red and blue already in the UI library's order.
    constexpr std::uint32_t Rgb(std::uint32_t Value, std::uint32_t Alpha = 255) noexcept
    {
        return (Alpha << 24) | ((Value & 0xFF) << 16) | (Value & 0xFF00) | (Value >> 16);
    }

    namespace Palette
    {
        inline constexpr std::uint32_t Background = Rgb(0x0F0D1C);
        inline constexpr std::uint32_t Panel = Rgb(0x17152A);
        inline constexpr std::uint32_t Raised = Rgb(0x221F3D);
        inline constexpr std::uint32_t Border = Rgb(0x332E57);
        inline constexpr std::uint32_t Edge = Rgb(0x5A47B8);
        inline constexpr std::uint32_t Accent = Rgb(0x7C4DFF);
        inline constexpr std::uint32_t AccentSoft = Rgb(0x7C4DFF, 60);
        inline constexpr std::uint32_t Text = Rgb(0xE6E4F2);
        inline constexpr std::uint32_t Muted = Rgb(0x9491B3);
        inline constexpr std::uint32_t Green = Rgb(0x4ADE80);
        inline constexpr std::uint32_t Amber = Rgb(0xF5B942);
        inline constexpr std::uint32_t Red = Rgb(0xF0506A);
        inline constexpr std::uint32_t Blue = Rgb(0x5AA2FF);
    }

    struct Fonts
    {
        ImFont* Ui = nullptr;
        ImFont* Bold = nullptr;
        ImFont* Code = nullptr;
    };

    inline constexpr float BadgeSize = 18.0f;

    inline constexpr float UiFontSize = 16.5f;
    inline constexpr float CodeFontSize = 18.0f;

    // Loads the bundled fonts, with icons, and any installed fallback fonts for
    // other scripts. CodeFont overrides the code font when it names a file.
    Fonts LoadFonts(const std::filesystem::path& FontDirectory, const std::filesystem::path& CodeFont);
    void ApplyTheme();

    // A small "C++" badge at the given screen position, for file names.
    void DrawCppBadge(float X, float Y);
}
