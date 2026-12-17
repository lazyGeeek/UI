#pragma once

#include <atomic>
#include <string>
#include <string_view>

#include "ui/non_copyable.hpp"

namespace UI::Panels
{
    class IPanel : public NonCopyable
    {
    public:
        IPanel();
        virtual ~IPanel() = default;

        virtual void Draw() = 0;

        [[nodiscard]] std::string_view GetId() const;

        [[nodiscard]] bool IsEnabled() const;
        void SetEnabled(bool enabled);

    private:
        std::string m_id;
        std::atomic<bool> m_enabled = true;
    };
} // namespace UI::Panels
