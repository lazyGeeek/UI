#pragma once

#include "ui/panels/panel.hpp"
#include "ui/styling/style.hpp"

#include <imgui.h>

#include <memory>
#include <optional>
#include <string>

namespace UI
{
    class UIManager;
}

namespace UI::Styling
{
    class StyleEditorPanel : public Panels::IPanel
    {
    public:
        explicit StyleEditorPanel(UIManager& ui,
                                  std::string title = "Style Editor");
        ~StyleEditorPanel() override;

        void Draw() final;

        void Open();
        void Close();

        [[nodiscard]] bool IsOpened() const;
        [[nodiscard]] const std::string& GetTitle() const;

        void SetPosition(ImVec2 position);
        void SetSize(ImVec2 size);

        void SelectPreset(EStyle style);

        [[nodiscard]] std::optional<EStyle> GetPreset() const;

    private:
        class Window;

        void drawContent();
        void applyPreset(EStyle style);

        UIManager& m_ui;
        std::unique_ptr<Window> m_window;
        std::optional<EStyle> m_preset;
        std::optional<EStyle> m_pendingPreset;

        ImGuiStyle m_reference;
        bool m_hasReference = false;
    };
} // namespace UI::Styling

