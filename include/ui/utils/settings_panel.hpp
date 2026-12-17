#pragma once
#ifndef UI_UTILS_SETTINGS_PANEL_HPP_
#define UI_UTILS_SETTINGS_PANEL_HPP_

#include "ui/panels/window_panel.hpp"

namespace UI::Utils
{
    class SettingsPanel : public UI::Panels::WindowPanel
    {
    public:
        SettingsPanel();
        ~SettingsPanel() { }

        SettingsPanel(const SettingsPanel& other)             = delete;
        SettingsPanel(SettingsPanel&& other)                  = delete;
        SettingsPanel& operator=(const SettingsPanel& other)  = delete;
        SettingsPanel& operator=(const SettingsPanel&& other) = delete;
    };
}

#endif // UI_UTILS_SETTINGS_PANEL_HPP_
