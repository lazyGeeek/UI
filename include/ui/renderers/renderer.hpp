#pragma once

#include <string_view>

#include "ui/non_copyable.hpp"

struct ImDrawData;

namespace UI::Renderers
{
    class IRenderer : public NonCopyable
    {
    public:
        IRenderer() = default;
        virtual ~IRenderer() = default;

        virtual void Init() = 0;
        virtual void Shutdown() = 0;

        virtual void NewFrame() = 0;
        virtual void RenderDrawData(ImDrawData* drawData) = 0;

        virtual void ReloadFonts() = 0;

        [[nodiscard]] virtual bool IsInitialized() const = 0;
        [[nodiscard]] virtual std::string_view GetName() const = 0;
    };
} // namespace UI::Renderers

