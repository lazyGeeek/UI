#include "ui/panels/panel.hpp"

#include <cstdint>
#include <format>

namespace UI::Panels
{
    namespace
    {
        std::string makeUniqueId()
        {
            static std::atomic<std::uint64_t> nextId = 0;
            return std::format("##panel_{}",
                               nextId.fetch_add(1, std::memory_order_relaxed));
        }
    } // namespace

    IPanel::IPanel() : m_id(makeUniqueId())
    {}

    std::string_view IPanel::GetId() const
    {
        return m_id;
    }

    bool IPanel::IsEnabled() const
    {
        return m_enabled.load(std::memory_order_relaxed);
    }

    void IPanel::SetEnabled(bool enabled)
    {
        m_enabled.store(enabled, std::memory_order_relaxed);
    }
} // namespace UI::Panels
