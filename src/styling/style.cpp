#include "ui/styling/style.hpp"

#include <imgui.h>

#include <utility>

namespace UI::Styling
{
    namespace
    {
        void applyCustomDark()
        {
            ImGui::StyleColorsDark();

            ImGuiStyle& style = ImGui::GetStyle();
            ImVec4* colors = style.Colors;

            // clang-format off
            style.WindowPadding     = ImVec2 { 15.0f, 15.0f };
            style.WindowRounding    = 3.0f;
            style.FramePadding      = ImVec2 { 5.0f, 5.0f };
            style.FrameRounding     = 3.0f;
            style.ItemSpacing       = ImVec2 { 12.0f, 8.0f };
            style.ItemInnerSpacing  = ImVec2 { 8.0f, 6.0f };
            style.IndentSpacing     = 25.0f;
            style.ScrollbarSize     = 15.0f;
            style.ScrollbarRounding = 5.0f;
            style.GrabMinSize       = 5.0f;
            style.GrabRounding      = 0.0f;
            style.TabRounding       = 0.0f;
            style.ChildRounding     = 0.0f;
            style.PopupRounding     = 0.0f;

            style.WindowBorderSize = 1.0f;
            style.FrameBorderSize  = 0.0f;
            style.PopupBorderSize  = 1.0f;

            colors[ImGuiCol_Text]                  = ImVec4 { 0.96f, 0.96f, 0.99f, 1.00f };
            colors[ImGuiCol_TextDisabled]          = ImVec4 { 0.50f, 0.50f, 0.50f, 1.00f };
            colors[ImGuiCol_WindowBg]              = ImVec4 { 0.09f, 0.09f, 0.10f, 1.00f };
            colors[ImGuiCol_ChildBg]               = ImVec4 { 0.09f, 0.09f, 0.10f, 1.00f };
            colors[ImGuiCol_PopupBg]               = ImVec4 { 0.06f, 0.06f, 0.07f, 1.00f };
            colors[ImGuiCol_Border]                = ImVec4 { 0.12f, 0.12f, 0.14f, 1.00f };
            colors[ImGuiCol_BorderShadow]          = ImVec4 { 0.00f, 0.00f, 0.00f, 0.00f };
            colors[ImGuiCol_FrameBg]               = ImVec4 { 0.12f, 0.12f, 0.13f, 1.00f };
            colors[ImGuiCol_FrameBgHovered]        = ImVec4 { 0.20f, 0.20f, 0.22f, 1.00f };
            colors[ImGuiCol_FrameBgActive]         = ImVec4 { 0.27f, 0.27f, 0.29f, 1.00f };
            colors[ImGuiCol_TitleBg]               = ImVec4 { 0.07f, 0.07f, 0.07f, 1.00f };
            colors[ImGuiCol_TitleBgActive]         = ImVec4 { 0.07f, 0.07f, 0.07f, 1.00f };
            colors[ImGuiCol_TitleBgCollapsed]      = ImVec4 { 0.07f, 0.07f, 0.07f, 1.00f };
            colors[ImGuiCol_MenuBarBg]             = ImVec4 { 0.07f, 0.07f, 0.07f, 1.00f };
            colors[ImGuiCol_ScrollbarBg]           = ImVec4 { 0.07f, 0.07f, 0.07f, 1.00f };
            colors[ImGuiCol_ScrollbarGrab]         = ImVec4 { 0.31f, 0.31f, 0.32f, 1.00f };
            colors[ImGuiCol_ScrollbarGrabHovered]  = ImVec4 { 0.41f, 0.41f, 0.42f, 1.00f };
            colors[ImGuiCol_ScrollbarGrabActive]   = ImVec4 { 0.51f, 0.51f, 0.53f, 1.00f };
            colors[ImGuiCol_CheckMark]             = ImVec4 { 0.44f, 0.44f, 0.47f, 1.00f };
            colors[ImGuiCol_SliderGrab]            = ImVec4 { 0.44f, 0.44f, 0.47f, 1.00f };
            colors[ImGuiCol_SliderGrabActive]      = ImVec4 { 0.59f, 0.59f, 0.61f, 1.00f };
            colors[ImGuiCol_Button]                = ImVec4 { 0.20f, 0.20f, 0.22f, 1.00f };
            colors[ImGuiCol_ButtonHovered]         = ImVec4 { 0.44f, 0.44f, 0.47f, 1.00f };
            colors[ImGuiCol_ButtonActive]          = ImVec4 { 0.59f, 0.59f, 0.61f, 1.00f };
            colors[ImGuiCol_Header]                = ImVec4 { 0.20f, 0.20f, 0.22f, 1.00f };
            colors[ImGuiCol_HeaderHovered]         = ImVec4 { 0.44f, 0.44f, 0.47f, 1.00f };
            colors[ImGuiCol_HeaderActive]          = ImVec4 { 0.59f, 0.59f, 0.61f, 1.00f };
            colors[ImGuiCol_Separator]             = ImVec4 { 1.00f, 1.00f, 1.00f, 0.20f };
            colors[ImGuiCol_SeparatorHovered]      = ImVec4 { 0.44f, 0.44f, 0.47f, 0.39f };
            colors[ImGuiCol_SeparatorActive]       = ImVec4 { 0.44f, 0.44f, 0.47f, 0.59f };
            colors[ImGuiCol_ResizeGrip]            = ImVec4 { 0.26f, 0.59f, 0.98f, 0.00f };
            colors[ImGuiCol_ResizeGripHovered]     = ImVec4 { 0.26f, 0.59f, 0.98f, 0.00f };
            colors[ImGuiCol_ResizeGripActive]      = ImVec4 { 0.26f, 0.59f, 0.98f, 0.00f };
            colors[ImGuiCol_Tab]                   = ImVec4 { 0.20f, 0.20f, 0.22f, 1.00f };
            colors[ImGuiCol_TabHovered]            = ImVec4 { 0.44f, 0.44f, 0.47f, 1.00f };
            colors[ImGuiCol_TabActive]             = ImVec4 { 0.44f, 0.44f, 0.47f, 1.00f };
            colors[ImGuiCol_TabUnfocused]          = ImVec4 { 0.20f, 0.20f, 0.22f, 0.39f };
            colors[ImGuiCol_TabUnfocusedActive]    = ImVec4 { 0.44f, 0.44f, 0.47f, 0.39f };
            colors[ImGuiCol_DockingPreview]        = ImVec4 { 0.91f, 0.62f, 0.00f, 0.78f };
            colors[ImGuiCol_DockingEmptyBg]        = ImVec4 { 0.20f, 0.20f, 0.20f, 1.00f };
            colors[ImGuiCol_PlotLines]             = ImVec4 { 0.96f, 0.96f, 0.99f, 1.00f };
            colors[ImGuiCol_PlotLinesHovered]      = ImVec4 { 0.12f, 1.00f, 0.12f, 1.00f };
            colors[ImGuiCol_PlotHistogram]         = ImVec4 { 0.96f, 0.96f, 0.99f, 1.00f };
            colors[ImGuiCol_PlotHistogramHovered]  = ImVec4 { 0.12f, 1.00f, 0.12f, 1.00f };
            colors[ImGuiCol_TextSelectedBg]        = ImVec4 { 0.26f, 0.59f, 0.98f, 0.35f };
            colors[ImGuiCol_DragDropTarget]        = ImVec4 { 0.91f, 0.62f, 0.00f, 1.00f };
            colors[ImGuiCol_NavHighlight]          = ImVec4 { 0.26f, 0.59f, 0.98f, 1.00f };
            colors[ImGuiCol_NavWindowingHighlight] = ImVec4 { 1.00f, 1.00f, 1.00f, 0.70f };
            colors[ImGuiCol_NavWindowingDimBg]     = ImVec4 { 0.80f, 0.80f, 0.80f, 0.20f };
            colors[ImGuiCol_ModalWindowDimBg]      = ImVec4 { 0.80f, 0.80f, 0.80f, 0.35f };
            // clang-format on
        }
    } // namespace

    void ApplyStyle(EStyle style)
    {
        switch (style) {
        case EStyle::ImClassicStyle:
            ImGui::StyleColorsClassic();
            return;
        case EStyle::ImDarkStyle:
            ImGui::StyleColorsDark();
            return;
        case EStyle::ImLightStyle:
            ImGui::StyleColorsLight();
            return;
        case EStyle::CustomDark:
            applyCustomDark();
            return;
        }
        std::unreachable();
    }

    std::string_view ToString(EStyle style)
    {
        switch (style) {
        case EStyle::ImClassicStyle:
            return "ImGui Classic";
        case EStyle::ImDarkStyle:
            return "ImGui Dark";
        case EStyle::ImLightStyle:
            return "ImGui Light";
        case EStyle::CustomDark:
            return "Custom Dark";
        }
        std::unreachable();
    }
} // namespace UI::Styling
