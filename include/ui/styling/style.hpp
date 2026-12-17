#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace UI::Styling
{
    enum class EStyle : std::uint8_t
    {
        ImClassicStyle,
        ImDarkStyle,
        ImLightStyle,
        CustomDark
    };

    inline constexpr std::array AllStyles { EStyle::ImClassicStyle,
                                            EStyle::ImDarkStyle,
                                            EStyle::ImLightStyle,
                                            EStyle::CustomDark };

    void ApplyStyle(EStyle style);

    [[nodiscard]] std::string_view ToString(EStyle style);
} // namespace UI::Styling

