#pragma once

#include "ui/panels/panel.hpp"

#include <imgui.h>

#include <functional>
#include <optional>
#include <string>

namespace UI::Panels
{
    struct WindowPanelSettings
    {
        bool Closable = true;
        bool Resizable = true;
        bool Movable = true;
        bool Dockable = true;
        bool Scrollable = true;
        bool HideBackground = false;
        bool ForceHorizontalScrollbar = false;
        bool ForceVerticalScrollbar = false;
        bool AllowHorizontalScrollbar = true;
        bool BringToFrontOnFocus = true;
        bool Collapsable = true;
        bool AllowInputs = true;
        bool TitleBar = true;
        bool AutoSize = false;
        bool Paddings = true;

        bool operator==(const WindowPanelSettings& other) const = default;
    };

    [[nodiscard]] ImGuiWindowFlags
    ToImGuiWindowFlags(const WindowPanelSettings& settings);

    class WindowPanel : public IPanel
    {
    public:
        explicit WindowPanel(std::string title,
                             WindowPanelSettings settings = {});
        ~WindowPanel() override = default;

        void Open();
        void Close();
        void SetOpened(bool opened);

        [[nodiscard]] bool IsOpened() const;

        void Focus();

        [[nodiscard]] bool IsHovered() const;
        [[nodiscard]] bool IsFocused() const;
        [[nodiscard]] bool IsAppearing() const;
        [[nodiscard]] ImVec2 GetPosition() const;
        [[nodiscard]] ImVec2 GetSize() const;

        void SetPosition(ImVec2 position);
        void SetSize(ImVec2 size);

        [[nodiscard]] const std::string& GetTitle() const;
        void SetTitle(std::string title);

        [[nodiscard]] const WindowPanelSettings& GetSettings() const;
        void SetSettings(const WindowPanelSettings& settings);

        void SetOnOpen(std::function<void()> callback);
        void SetOnClose(std::function<void()> callback);

        [[nodiscard]] std::string GetImGuiLabel() const;

        void Draw() final;

    protected:
        virtual void DrawContent();

    private:
        std::string m_title;
        WindowPanelSettings m_settings;

        std::function<void()> m_onOpen;
        std::function<void()> m_onClose;

        std::optional<ImVec2> m_pendingPosition;
        std::optional<ImVec2> m_pendingSize;

        ImVec2 m_position { 0.0f, 0.0f };
        ImVec2 m_size { 0.0f, 0.0f };

        bool m_opened = true;
        bool m_hovered = false;
        bool m_focused = false;
        bool m_appearing = false;
        bool m_mustFocus = false;
    };
} // namespace UI::Panels
