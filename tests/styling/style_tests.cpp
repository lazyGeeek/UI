#include "imgui_fixture.hpp"
#include "ui/styling/style.hpp"

#include <gtest/gtest.h>
#include <imgui.h>

#include <array>

namespace UI::Styling
{
    namespace
    {
        void ExpectColor(const ImVec4& actual, const ImVec4& expected)
        {
            EXPECT_FLOAT_EQ(actual.x, expected.x);
            EXPECT_FLOAT_EQ(actual.y, expected.y);
            EXPECT_FLOAT_EQ(actual.z, expected.z);
            EXPECT_FLOAT_EQ(actual.w, expected.w);
        }

        ImGuiStyle ReferenceStyle(void (*styleColors)(ImGuiStyle*))
        {
            ImGuiStyle style;
            styleColors(&style);
            return style;
        }
    } // namespace

    using StyleTest = TestSupport::ImGuiFixture;

    TEST_F(StyleTest, ImGuiStylesMatchImGuiColors)
    {
        struct Case
        {
            EStyle Style;
            void (*Reference)(ImGuiStyle*);
        };

        const auto cases = std::to_array<Case>({
            { .Style = EStyle::ImClassicStyle,
              .Reference = ImGui::StyleColorsClassic },
            { .Style = EStyle::ImDarkStyle,
              .Reference = ImGui::StyleColorsDark },
            { .Style = EStyle::ImLightStyle,
              .Reference = ImGui::StyleColorsLight },
        });

        for (const Case& testCase : cases) {
            ApplyStyle(testCase.Style);
            const ImGuiStyle expected = ReferenceStyle(testCase.Reference);

            for (int color = 0; color < ImGuiCol_COUNT; ++color)
                ExpectColor(ImGui::GetStyle().Colors[color],
                            expected.Colors[color]);
        }
    }

    TEST_F(StyleTest, CustomDarkSetsColorsAndMetrics)
    {
        ApplyStyle(EStyle::CustomDark);
        const ImGuiStyle& style = ImGui::GetStyle();

        ExpectColor(style.Colors[ImGuiCol_WindowBg],
                    { 0.09f, 0.09f, 0.10f, 1.00f });

        ExpectColor(style.Colors[ImGuiCol_Text],
                    { 0.96f, 0.96f, 0.99f, 1.00f });

        ExpectColor(style.Colors[ImGuiCol_DockingPreview],
                    { 0.91f, 0.62f, 0.00f, 0.78f });

        EXPECT_FLOAT_EQ(style.WindowPadding.x, 15.0f);
        EXPECT_FLOAT_EQ(style.WindowRounding, 3.0f);
        EXPECT_FLOAT_EQ(style.ScrollbarSize, 15.0f);
    }

    TEST_F(StyleTest, CustomDarkIsIndependentOfPreviousStyle)
    {
        ApplyStyle(EStyle::ImLightStyle);
        ApplyStyle(EStyle::CustomDark);

        const ImVec4 afterLight =
            ImGui::GetStyle().Colors[ImGuiCol_TableHeaderBg];

        ApplyStyle(EStyle::ImClassicStyle);
        ApplyStyle(EStyle::CustomDark);

        const ImVec4 afterClassic =
            ImGui::GetStyle().Colors[ImGuiCol_TableHeaderBg];

        ExpectColor(afterLight, afterClassic);
    }

    TEST_F(StyleTest, StyledFrameRenders)
    {
        ApplyStyle(EStyle::CustomDark);

        const auto draw = [] {
            ImGui::Begin("Styled");
            ImGui::TextUnformatted("text");
            ImGui::End();
        };

        RunFrame(draw);
        RunFrame(draw);
        EXPECT_GT(ImGui::GetDrawData()->TotalVtxCount, 0);
    }
} // namespace UI::Styling

