#include "ui/utils/settings_panel.hpp"
#include "ui/widgets/texts/text.hpp"

namespace UI::Utils
{
    SettingsPanel::SettingsPanel() : UI::Panels::WindowPanel("Settings Panel")
    {
        CreateWidget<UI::Widgets::Texts::Text>("Hello World");
    }
}
