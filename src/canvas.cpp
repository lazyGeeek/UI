#include "ui/canvas.hpp"

#include <imgui.h>

#include <algorithm>

namespace UI
{
    bool Canvas::AddPanel(std::shared_ptr<Panels::IPanel> panel)
    {
        if (!panel)
            return false;

        const std::scoped_lock lock(m_mutex);
        if (std::ranges::contains(m_panels, panel))
            return false;

        m_panels.push_back(std::move(panel));
        return true;
    }

    bool Canvas::RemovePanel(const std::shared_ptr<Panels::IPanel>& panel)
    {
        std::shared_ptr<Panels::IPanel> removed;
        {
            const std::scoped_lock lock(m_mutex);
            const auto it = std::ranges::find(m_panels, panel);

            if (it == m_panels.end())
                return false;

            removed = std::move(*it);
            m_panels.erase(it);
        }

        return true;
    }

    void Canvas::RemoveAllPanels()
    {
        std::vector<std::shared_ptr<Panels::IPanel>> removed;
        {
            const std::scoped_lock lock(m_mutex);
            removed.swap(m_panels);
        }
    }

    bool Canvas::HasPanel(const std::shared_ptr<Panels::IPanel>& panel) const
    {
        const std::scoped_lock lock(m_mutex);
        return std::ranges::contains(m_panels, panel);
    }

    std::size_t Canvas::GetPanelCount() const
    {
        const std::scoped_lock lock(m_mutex);
        return m_panels.size();
    }

    std::vector<std::shared_ptr<Panels::IPanel>> Canvas::GetPanels() const
    {
        const std::scoped_lock lock(m_mutex);
        return m_panels;
    }

    void Canvas::SetDockspace(bool dockspace)
    {
        m_dockspace = dockspace;
    }

    bool Canvas::IsDockspace() const
    {
        return m_dockspace;
    }

    void Canvas::Draw()
    {
        if (m_dockspace &&
            (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_DockingEnable) != 0)
            ImGui::DockSpaceOverViewport(
                0, ImGui::GetMainViewport(),
                ImGuiDockNodeFlags_PassthruCentralNode);

        for (const auto& panel : GetPanels())
            if (panel->IsEnabled())
                panel->Draw();
    }
} // namespace UI

