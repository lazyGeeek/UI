#pragma once

#include "ui/panels/panel.hpp"

#include <functional>

namespace UI::TestSupport
{
    class FunctionPanel : public Panels::IPanel
    {
    public:
        FunctionPanel() = default;
        explicit FunctionPanel(std::function<void()> draw)
            : m_draw(std::move(draw))
        {}

        void Draw() override
        {
            if (m_draw)
                m_draw();
        }

        void SetDraw(std::function<void()> draw)
        {
            m_draw = std::move(draw);
        }

    private:
        std::function<void()> m_draw;
    };

    template <typename Base> class ContentPanel : public Base
    {
    public:
        using Base::Base;

        void SetContent(std::function<void()> content)
        {
            m_content = std::move(content);
        }

    protected:
        void DrawContent() override
        {
            if (m_content)
                m_content();
        }

    private:
        std::function<void()> m_content;
    };
} // namespace UI::TestSupport

