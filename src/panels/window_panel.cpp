#include "panels/window_panel.hpp"

#include <format>
#include <utility>

namespace UI::Panels
{
    ImGuiWindowFlags ToImGuiWindowFlags(const WindowPanelSettings& settings)
    {
        ImGuiWindowFlags flags = ImGuiWindowFlags_None;

        if (!settings.Resizable)
            flags |= ImGuiWindowFlags_NoResize;

        if (!settings.Movable)
            flags |= ImGuiWindowFlags_NoMove;

        if (!settings.Dockable)
            flags |= ImGuiWindowFlags_NoDocking;

        if (!settings.Scrollable)
            flags |= ImGuiWindowFlags_NoScrollbar |
                     ImGuiWindowFlags_NoScrollWithMouse;

        if (settings.HideBackground)
            flags |= ImGuiWindowFlags_NoBackground;

        if (settings.ForceHorizontalScrollbar)
            flags |= ImGuiWindowFlags_AlwaysHorizontalScrollbar;

        if (settings.ForceVerticalScrollbar)
            flags |= ImGuiWindowFlags_AlwaysVerticalScrollbar;

        if (settings.AllowHorizontalScrollbar)
            flags |= ImGuiWindowFlags_HorizontalScrollbar;

        if (!settings.BringToFrontOnFocus)
            flags |= ImGuiWindowFlags_NoBringToFrontOnFocus;

        if (!settings.Collapsable)
            flags |= ImGuiWindowFlags_NoCollapse;

        if (!settings.AllowInputs)
            flags |= ImGuiWindowFlags_NoInputs;

        if (!settings.TitleBar)
            flags |= ImGuiWindowFlags_NoTitleBar;

        if (settings.AutoSize)
            flags |= ImGuiWindowFlags_AlwaysAutoResize;

        return flags;
    }

    WindowPanel::WindowPanel(std::string title, WindowPanelSettings settings)
        : m_title(std::move(title)), m_settings(settings)
    {}

    void WindowPanel::Open()
    {
        SetOpened(true);
    }

    void WindowPanel::Close()
    {
        SetOpened(false);
    }

    void WindowPanel::SetOpened(bool opened)
    {
        if (m_opened == opened)
            return;

        m_opened = opened;

        if (m_opened && m_onOpen)
            m_onOpen();
        else if (!m_opened && m_onClose)
            m_onClose();
    }

    bool WindowPanel::IsOpened() const
    {
        return m_opened;
    }

    void WindowPanel::Focus()
    {
        m_mustFocus = true;
    }

    bool WindowPanel::IsHovered() const
    {
        return m_hovered;
    }

    bool WindowPanel::IsFocused() const
    {
        return m_focused;
    }

    bool WindowPanel::IsAppearing() const
    {
        return m_appearing;
    }

    ImVec2 WindowPanel::GetPosition() const
    {
        return m_position;
    }

    ImVec2 WindowPanel::GetSize() const
    {
        return m_size;
    }

    void WindowPanel::SetPosition(ImVec2 position)
    {
        if (position.x < 0.0f || position.y < 0.0f)
            return;

        m_pendingPosition = position;
    }

    void WindowPanel::SetSize(ImVec2 size)
    {
        if (size.x < 0.0f || size.y < 0.0f)
            return;

        m_pendingSize = size;
    }

    const std::string& WindowPanel::GetTitle() const
    {
        return m_title;
    }

    void WindowPanel::SetTitle(std::string title)
    {
        m_title = std::move(title);
    }

    const WindowPanelSettings& WindowPanel::GetSettings() const
    {
        return m_settings;
    }

    void WindowPanel::SetSettings(const WindowPanelSettings& settings)
    {
        m_settings = settings;
    }

    void WindowPanel::SetOnOpen(std::function<void()> callback)
    {
        m_onOpen = std::move(callback);
    }

    void WindowPanel::SetOnClose(std::function<void()> callback)
    {
        m_onClose = std::move(callback);
    }

    std::string WindowPanel::GetImGuiLabel() const
    {
        return std::format("{}###{}", m_title, GetId().substr(2));
    }

    void WindowPanel::Draw()
    {
        if (!m_opened)
            return;

        if (const auto position =
                std::exchange(m_pendingPosition, std::nullopt))
            ImGui::SetNextWindowPos(*position);

        if (const auto size = std::exchange(m_pendingSize, std::nullopt))
            ImGui::SetNextWindowSize(*size);

        if (std::exchange(m_mustFocus, false))
            ImGui::SetNextWindowFocus();

        if (!m_settings.Paddings)
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                                ImVec2 { 0.0f, 0.0f });

        bool opened = true;
        const std::string label = GetImGuiLabel();
        const bool visible =
            ImGui::Begin(label.c_str(), m_settings.Closable ? &opened : nullptr,
                         ToImGuiWindowFlags(m_settings));

        if (!m_settings.Paddings)
            ImGui::PopStyleVar();

        m_hovered = ImGui::IsWindowHovered();
        m_focused = ImGui::IsWindowFocused();
        m_appearing = ImGui::IsWindowAppearing();
        m_position = ImGui::GetWindowPos();
        m_size = ImGui::GetWindowSize();

        if (visible)
            DrawContent();

        ImGui::End();

        if (!opened)
            Close();
    }

    void WindowPanel::DrawContent()
    {}
} // namespace UI::Panels
