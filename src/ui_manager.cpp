#include "ui/ui_manager.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace UI
{
    UIManager::UIManager(std::unique_ptr<Renderers::IRenderer> renderer,
                         const std::filesystem::path& layoutFile)
        : m_renderer(std::move(renderer))
    {
        if (!m_renderer)
            throw std::invalid_argument("UIManager: renderer must not be null");

        IMGUI_CHECKVERSION();
        m_context = ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigWindowsMoveFromTitleBarOnly = true;
        io.IniFilename = nullptr;
        SetLayoutSaveFile(layoutFile);

        try {
            m_renderer->Init();
        } catch (...) {
            ImGui::DestroyContext(std::exchange(m_context, nullptr));
            throw;
        }
    }

    UIManager::~UIManager()
    {
        makeCurrent();

        m_canvas.RemoveAllPanels();
        m_fonts.clear();
        m_renderer->Shutdown();

        ImGui::DestroyContext(std::exchange(m_context, nullptr));
    }

    void UIManager::ApplyStyle(Styling::EStyle style)
    {
        makeCurrent();
        Styling::ApplyStyle(style);
    }

    std::expected<void, EFontError>
    UIManager::LoadFont(const std::string& id,
                        const std::filesystem::path& fontFile, float fontSize)
    {
        if (m_fonts.contains(id))
            return std::unexpected(EFontError::AlreadyLoaded);

        if (!(fontSize > 0.0f))
            return std::unexpected(EFontError::InvalidSize);

        std::error_code error;
        if (!std::filesystem::is_regular_file(fontFile, error))
            return std::unexpected(EFontError::FileNotFound);

        makeCurrent();
        addDefaultFontIfMissing();
        ImFont* font = ImGui::GetIO().Fonts->AddFontFromFileTTF(
            fontFile.string().c_str(), scaledSize(fontSize));

        if (font == nullptr)
            return std::unexpected(EFontError::LoadFailed);

        m_fonts.emplace(
            id,
            LoadedFont { .File = fontFile, .Size = fontSize, .Font = font });

        m_fontsDirty = true;
        return {};
    }

    bool UIManager::UnloadFont(const std::string& id)
    {
        const auto it = m_fonts.find(id);

        if (it == m_fonts.end())
            return false;

        if (m_activeFont == id)
            UseDefaultFont();

        m_fonts.erase(it);
        return true;
    }

    bool UIManager::UseFont(const std::string& id)
    {
        const auto it = m_fonts.find(id);

        if (it == m_fonts.end())
            return false;

        makeCurrent();
        ImGui::GetIO().FontDefault = it->second.Font;
        m_activeFont = id;
        return true;
    }

    void UIManager::UseDefaultFont()
    {
        makeCurrent();
        ImGui::GetIO().FontDefault = nullptr;
        m_activeFont.clear();
    }

    bool UIManager::SetFontSize(float pixels)
    {
        if (!(pixels >= MinFontSize && pixels <= MaxFontSize))
            return false;

        const auto active = m_fonts.find(m_activeFont);
        const float baseSize =
            active != m_fonts.end() ? active->second.Size : DefaultFontSize;
        const float scale = pixels / baseSize;

        if (scale == m_fontScale)
            return true;

        m_fontScale = scale;
        m_rebuildFonts = true;
        m_fontsDirty = true;

        return true;
    }

    float UIManager::GetFontSize() const
    {
        const auto active = m_fonts.find(m_activeFont);
        const float baseSize =
            active != m_fonts.end() ? active->second.Size : DefaultFontSize;

        return baseSize * m_fontScale;
    }

    float UIManager::scaledSize(float size) const
    {
        return std::max(1.0f, std::round(size * m_fontScale));
    }

    void UIManager::addDefaultFontIfMissing()
    {
        ImFontAtlas& atlas = *ImGui::GetIO().Fonts;

        if (!atlas.Fonts.empty())
            return;

        ImFontConfig config;
        config.SizePixels = scaledSize(DefaultFontSize);
        atlas.AddFontDefault(&config);
    }

    void UIManager::rebuildFonts()
    {
        ImGuiIO& io = ImGui::GetIO();
        io.Fonts->Clear();
        addDefaultFontIfMissing();

        for (auto& [id, font] : m_fonts) {
            std::error_code error;
            font.Font =
                std::filesystem::is_regular_file(font.File, error)
                    ? io.Fonts->AddFontFromFileTTF(font.File.string().c_str(),
                                                   scaledSize(font.Size))
                    : nullptr;

            if (font.Font == nullptr)
                font.Font = io.Fonts->Fonts.front();
        }

        const auto active = m_fonts.find(m_activeFont);
        io.FontDefault =
            active != m_fonts.end() ? active->second.Font : nullptr;
    }

    bool UIManager::HasFont(const std::string& id) const
    {
        return m_fonts.contains(id);
    }

    void UIManager::EnableLayoutSave(bool enabled)
    {
        makeCurrent();
        ImGui::GetIO().IniFilename =
            (enabled && !m_layoutFile.empty()) ? m_layoutFile.c_str() : nullptr;
    }

    bool UIManager::IsLayoutSaveEnabled() const
    {
        makeCurrent();
        return ImGui::GetIO().IniFilename != nullptr;
    }

    void UIManager::SetLayoutSaveFile(const std::filesystem::path& file)
    {
        m_layoutFile = file.string();
        EnableLayoutSave(!m_layoutFile.empty());
    }

    std::filesystem::path UIManager::GetLayoutSaveFile() const
    {
        return m_layoutFile;
    }

    void UIManager::SetLayoutAutosaveFrequency(float seconds)
    {
        makeCurrent();
        ImGui::GetIO().IniSavingRate = seconds;
    }

    float UIManager::GetLayoutAutosaveFrequency() const
    {
        makeCurrent();
        return ImGui::GetIO().IniSavingRate;
    }

    void UIManager::LoadLayout(const std::filesystem::path& file) const
    {
        makeCurrent();
        ImGui::LoadIniSettingsFromDisk(file.string().c_str());
    }

    void UIManager::EnableDocking(bool enabled)
    {
        makeCurrent();
        ImGuiIO& io = ImGui::GetIO();

        if (enabled)
            io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        else
            io.ConfigFlags &= ~ImGuiConfigFlags_DockingEnable;
    }

    bool UIManager::IsDockingEnabled() const
    {
        makeCurrent();
        return (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_DockingEnable) !=
               0;
    }

    Canvas& UIManager::GetCanvas()
    {
        return m_canvas;
    }

    const Canvas& UIManager::GetCanvas() const
    {
        return m_canvas;
    }

    Renderers::IRenderer& UIManager::GetRenderer() const
    {
        return *m_renderer;
    }

    ImGuiContext* UIManager::GetContext() const
    {
        return m_context;
    }

    void UIManager::Render()
    {
        makeCurrent();

        if (std::exchange(m_rebuildFonts, false))
            rebuildFonts();

        if (std::exchange(m_fontsDirty, false))
            m_renderer->ReloadFonts();

        m_renderer->NewFrame();
        ImGui::NewFrame();

        m_canvas.Draw();

        ImGui::Render();
        m_renderer->RenderDrawData(ImGui::GetDrawData());
    }

    void UIManager::makeCurrent() const
    {
        ImGui::SetCurrentContext(m_context);
    }
} // namespace UI

