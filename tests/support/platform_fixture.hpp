#pragma once

#include "ui/platform.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdlib>
#include <string_view>

#if defined(UI_PLATFORM_SDL3)
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_video.h>
#else
#include <GLFW/glfw3.h>
#endif

#if defined(__linux__)
#include <dlfcn.h>
#include <link.h>
#endif

namespace UI::TestSupport
{
    inline bool IsGpuRequired()
    {
        const char* value = std::getenv("UI_TESTS_REQUIRE_GPU");

        return value != nullptr && *value != '\0' &&
               std::string_view { value } != "0";
    }

#define UI_SKIP_WITHOUT_GPU(reason)                                            \
    do {                                                                       \
        if (::UI::TestSupport::IsGpuRequired())                                \
            GTEST_FAIL() << (reason) << " (UI_TESTS_REQUIRE_GPU is set)";      \
        GTEST_SKIP() << (reason);                                              \
    } while (false)

    inline void PinLoadedLibraries()
    {
#if defined(__linux__)
        dl_iterate_phdr(
            [](dl_phdr_info* info, std::size_t /*size*/,
               void* /*data*/) -> int {
                if (info->dlpi_name != nullptr && info->dlpi_name[0] != '\0')
                    dlopen(info->dlpi_name,
                           RTLD_LAZY | RTLD_NOLOAD | RTLD_NODELETE);
                return 0;
            },
            nullptr);
#endif
    }

    enum class EGraphicsApi : std::uint8_t
    {
        OpenGL,
        Vulkan
    };

    // A hidden window of the platform UI is built for: GLFW or SDL3.
    class PlatformFixture : public ::testing::Test
    {
    protected:
        void CreateHiddenWindow(EGraphicsApi api)
        {
#if defined(UI_PLATFORM_SDL3)
            if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
                UI_SKIP_WITHOUT_GPU(
                    "SDL could not be initialized (no video driver?)");
            m_platformInitialized = true;

            SDL_WindowFlags flags = SDL_WINDOW_HIDDEN;
            if (api == EGraphicsApi::OpenGL) {
                flags |= SDL_WINDOW_OPENGL;
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                                    SDL_GL_CONTEXT_PROFILE_CORE);
            } else {
                flags |= SDL_WINDOW_VULKAN;
            }

            m_window = SDL_CreateWindow("UITests", 320, 240, flags);
            if (m_window == nullptr)
                UI_SKIP_WITHOUT_GPU("SDL could not create a window");

            if (api == EGraphicsApi::OpenGL) {
                m_glContext = SDL_GL_CreateContext(m_window);
                if (m_glContext == nullptr)
                    UI_SKIP_WITHOUT_GPU(
                        "SDL could not create an OpenGL context");
            }
#else
            if (glfwInit() != GLFW_TRUE)
                UI_SKIP_WITHOUT_GPU(
                    "GLFW could not be initialized (no display?)");
            m_platformInitialized = true;

            glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
            glfwWindowHint(GLFW_CLIENT_API, api == EGraphicsApi::OpenGL
                                                ? GLFW_OPENGL_API
                                                : GLFW_NO_API);

            if (api == EGraphicsApi::OpenGL) {
                glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
                glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
                glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
                glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
            }

            m_window = glfwCreateWindow(320, 240, "UITests", nullptr, nullptr);

            if (m_window == nullptr)
                UI_SKIP_WITHOUT_GPU("GLFW could not create a window");
#endif

            PinLoadedLibraries();
        }

        void MakeContextCurrent() const
        {
#if defined(UI_PLATFORM_SDL3)
            SDL_GL_MakeCurrent(m_window,
                               static_cast<SDL_GLContext>(m_glContext));
#else
            glfwMakeContextCurrent(m_window);
#endif
        }

        void SwapBuffers() const
        {
#if defined(UI_PLATFORM_SDL3)
            SDL_GL_SwapWindow(m_window);
#else
            glfwSwapBuffers(m_window);
#endif
        }

        template <typename Function>
        [[nodiscard]] static Function GetGLProcAddress(const char* name)
        {
#if defined(UI_PLATFORM_SDL3)
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
            return reinterpret_cast<Function>(SDL_GL_GetProcAddress(name));
#else
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
            return reinterpret_cast<Function>(glfwGetProcAddress(name));
#endif
        }

        void TearDown() override
        {
#if defined(UI_PLATFORM_SDL3)
            if (m_glContext != nullptr)
                SDL_GL_DestroyContext(static_cast<SDL_GLContext>(m_glContext));

            if (m_window != nullptr)
                SDL_DestroyWindow(m_window);

            if (m_platformInitialized)
                SDL_QuitSubSystem(SDL_INIT_VIDEO);
#else
            if (m_window != nullptr)
                glfwDestroyWindow(m_window);

            if (m_platformInitialized)
                glfwTerminate();
#endif
        }

        Platform::NativeWindow* m_window = nullptr;
        void* m_glContext = nullptr; // SDL3 only

    private:
        bool m_platformInitialized = false;
    };
} // namespace UI::TestSupport
