#pragma once

#include "ui/canvas.hpp"
#include "ui/non_copyable.hpp"
#include "ui/renderers/renderer.hpp"
#include "ui/styling/style.hpp"

#include <cstdint>
#include <expected>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>

struct ImFont;
struct ImGuiContext;

namespace UI
{
    enum class EFontError : std::uint8_t
    {
        AlreadyLoaded, // A font with this ID is already loaded.
        FileNotFound,  // The font file does not exist or is not a file.
        InvalidSize,   // The font size is not positive.
        LoadFailed     // ImGui could not read the font.
    };

    class UIManager : public NonCopyable
    {
    public:
        explicit UIManager(std::unique_ptr<Renderers::IRenderer> renderer,
                           const std::filesystem::path& layoutFile = {});
        ~UIManager();

        void ApplyStyle(Styling::EStyle style);

        std::expected<void, EFontError>
        LoadFont(const std::string& id, const std::filesystem::path& fontFile,
                 float fontSize);

        bool UnloadFont(const std::string& id);
        bool UseFont(const std::string& id);
        void UseDefaultFont();

        [[nodiscard]] bool HasFont(const std::string& id) const;

        bool SetFontSize(float pixels);
        [[nodiscard]] float GetFontSize() const;

        static constexpr float DefaultFontSize = 13.0f; // ImGui's ProggyClean
        static constexpr float MinFontSize = 6.0f;
        static constexpr float MaxFontSize = 96.0f;

        void EnableLayoutSave(bool enabled);

        [[nodiscard]] bool IsLayoutSaveEnabled() const;
        void SetLayoutSaveFile(const std::filesystem::path& file);
        [[nodiscard]] std::filesystem::path GetLayoutSaveFile() const;
        void SetLayoutAutosaveFrequency(float seconds);
        [[nodiscard]] float GetLayoutAutosaveFrequency() const;

        void LoadLayout(const std::filesystem::path& file) const;

        void EnableDocking(bool enabled);
        [[nodiscard]] bool IsDockingEnabled() const;

        [[nodiscard]] Canvas& GetCanvas();
        [[nodiscard]] const Canvas& GetCanvas() const;

        [[nodiscard]] Renderers::IRenderer& GetRenderer() const;
        [[nodiscard]] ImGuiContext* GetContext() const;

        void Render();

    private:
        struct LoadedFont
        {
            std::filesystem::path File;
            float Size = 0.0f;
            ImFont* Font = nullptr;
        };

        void makeCurrent() const;
        [[nodiscard]] float scaledSize(float size) const;

        void addDefaultFontIfMissing();
        void rebuildFonts();

        ImGuiContext* m_context = nullptr;
        std::unique_ptr<Renderers::IRenderer> m_renderer;
        Canvas m_canvas;
        std::unordered_map<std::string, LoadedFont> m_fonts;
        std::string m_activeFont;
        float m_fontScale = 1.0f;
        std::string m_layoutFile;
        bool m_fontsDirty = false;
        bool m_rebuildFonts = false;
    };
} // namespace UI

