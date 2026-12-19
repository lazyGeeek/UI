#include "ui/styling/style_editor_panel.hpp"

#include "panels/window_panel.hpp"
#include "ui/ui_manager.hpp"

#include <algorithm>
#include <utility>

namespace UI::Styling
{
    class StyleEditorPanel::Window final : public Panels::WindowPanel
    {
    public:
        Window(StyleEditorPanel& owner, std::string title)
            : WindowPanel(std::move(title)), m_owner(owner)
        {}

    protected:
        void DrawContent() override
        {
            m_owner.drawContent();
        }

    private:
        StyleEditorPanel& m_owner;
    };

    StyleEditorPanel::StyleEditorPanel(UIManager& ui, std::string title)
        : m_ui(ui), m_window(std::make_unique<Window>(*this, std::move(title)))
    {}

    StyleEditorPanel::~StyleEditorPanel() = default;

    void StyleEditorPanel::Draw()
    {
        m_window->Draw();
    }

    void StyleEditorPanel::Open()
    {
        m_window->Open();
    }

    void StyleEditorPanel::Close()
    {
        m_window->Close();
    }

    bool StyleEditorPanel::IsOpened() const
    {
        return m_window->IsOpened();
    }

    const std::string& StyleEditorPanel::GetTitle() const
    {
        return m_window->GetTitle();
    }

    void StyleEditorPanel::SetPosition(ImVec2 position)
    {
        m_window->SetPosition(position);
    }

    void StyleEditorPanel::SetSize(ImVec2 size)
    {
        m_window->SetSize(size);
    }

    void StyleEditorPanel::SelectPreset(EStyle style)
    {
        m_pendingPreset = style;
    }

    std::optional<EStyle> StyleEditorPanel::GetPreset() const
    {
        return m_preset;
    }

    void StyleEditorPanel::applyPreset(EStyle style)
    {
        ApplyStyle(style);
        m_preset = style;
        m_reference = ImGui::GetStyle();
        m_hasReference = true;
    }

    void StyleEditorPanel::drawContent()
    {
        if (!m_hasReference) {
            m_reference = ImGui::GetStyle();
            m_hasReference = true;
        }

        if (const auto pending = std::exchange(m_pendingPreset, std::nullopt))
            applyPreset(*pending);

        float fontSize = m_ui.GetFontSize();

        // Applied once the edit is done (Enter, focus moved away or a +/-
        // click), so typing does not rebuild the fonts at every keystroke.
        ImGui::InputFloat("Font size", &fontSize, 1.0f, 4.0f, "%.0f px");
        if (ImGui::IsItemDeactivatedAfterEdit())
            m_ui.SetFontSize(std::clamp(fontSize, UIManager::MinFontSize,
                                        UIManager::MaxFontSize));

        const std::string preview =
            m_preset ? std::string(ToString(*m_preset)) : "Choose...";

        if (ImGui::BeginCombo("Preset", preview.c_str())) {
            for (const EStyle style : AllStyles) {
                const std::string name(ToString(style));

                if (ImGui::Selectable(name.c_str(), m_preset == style))
                    applyPreset(style);

                if (m_preset == style)
                    ImGui::SetItemDefaultFocus();
            }

            ImGui::EndCombo();
        }

        ImGui::Separator();
        ImGui::ShowStyleEditor(&m_reference);
    }
} // namespace UI::Styling

