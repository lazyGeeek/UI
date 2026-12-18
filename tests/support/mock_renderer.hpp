#pragma once

#include "imgui_fixture.hpp"
#include "ui/renderers/renderer.hpp"

#include <imgui.h>

#include <memory>
#include <stdexcept>

namespace UI::TestSupport
{
    struct RendererCalls
    {
        int Init = 0;
        int Shutdown = 0;
        int NewFrame = 0;
        int RenderDrawData = 0;
        int ReloadFonts = 0;
        ImDrawData* LastDrawData = nullptr;
    };

    class MockRenderer final : public Renderers::IRenderer
    {
    public:
        explicit MockRenderer(std::shared_ptr<RendererCalls> calls,
                              bool failInit = false)
            : m_calls(std::move(calls)), m_failInit(failInit)
        {}

        void Init() override
        {
            ++m_calls->Init;

            if (m_failInit)
                throw std::runtime_error(
                    "MockRenderer: init failure requested");

            m_initialized = true;
        }

        void Shutdown() override
        {
            ++m_calls->Shutdown;
            m_initialized = false;
        }

        void NewFrame() override
        {
            ++m_calls->NewFrame;
            PrepareHeadlessIO();
        }

        void RenderDrawData(ImDrawData* drawData) override
        {
            ++m_calls->RenderDrawData;
            m_calls->LastDrawData = drawData;
        }

        void ReloadFonts() override
        {
            ++m_calls->ReloadFonts;
            ImGui::GetIO().Fonts->Build();
        }

        [[nodiscard]] bool IsInitialized() const override
        {
            return m_initialized;
        }

        [[nodiscard]] std::string_view GetName() const override
        {
            return "Mock";
        }

    private:
        std::shared_ptr<RendererCalls> m_calls;
        bool m_failInit = false;
        bool m_initialized = false;
    };
} // namespace UI::TestSupport

