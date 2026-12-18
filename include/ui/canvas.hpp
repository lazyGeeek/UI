#pragma once

#include "ui/non_copyable.hpp"
#include "ui/panels/panel.hpp"

#include <atomic>
#include <concepts>
#include <cstddef>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace UI
{
    class Canvas : public NonCopyable
    {
    public:
        Canvas() = default;
        ~Canvas() = default;

        template <std::derived_from<Panels::IPanel> T, typename... Args>
            requires std::constructible_from<T, Args...>
        std::shared_ptr<T> CreatePanel(Args&&... args)
        {
            auto panel = std::make_shared<T>(std::forward<Args>(args)...);
            AddPanel(panel);

            return panel;
        }

        bool AddPanel(std::shared_ptr<Panels::IPanel> panel);

        bool RemovePanel(const std::shared_ptr<Panels::IPanel>& panel);
        void RemoveAllPanels();

        [[nodiscard]] bool
        HasPanel(const std::shared_ptr<Panels::IPanel>& panel) const;
        [[nodiscard]] std::size_t GetPanelCount() const;
        [[nodiscard]] std::vector<std::shared_ptr<Panels::IPanel>>
        GetPanels() const;

        void SetDockspace(bool dockspace);
        [[nodiscard]] bool IsDockspace() const;

        void Draw();

    private:
        mutable std::mutex m_mutex;
        std::vector<std::shared_ptr<Panels::IPanel>> m_panels;
        std::atomic<bool> m_dockspace = false;
    };
} // namespace UI

