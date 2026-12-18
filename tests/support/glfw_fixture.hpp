#pragma once

#include <GLFW/glfw3.h>
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdlib>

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

    class GlfwFixture : public ::testing::Test
    {
    protected:
        void CreateHiddenWindow(int clientApi)
        {
            if (glfwInit() != GLFW_TRUE)
                UI_SKIP_WITHOUT_GPU(
                    "GLFW could not be initialized (no display?)");
            m_glfwInitialized = true;

            glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
            glfwWindowHint(GLFW_CLIENT_API, clientApi);

            if (clientApi == GLFW_OPENGL_API) {
                glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
                glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
                glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
                glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
            }

            m_window = glfwCreateWindow(320, 240, "UITests", nullptr, nullptr);

            if (m_window == nullptr)
                UI_SKIP_WITHOUT_GPU("GLFW could not create a window");

            PinLoadedLibraries();
        }

        void TearDown() override
        {
            if (m_window != nullptr)
                glfwDestroyWindow(m_window);

            if (m_glfwInitialized)
                glfwTerminate();
        }

        GLFWwindow* m_window = nullptr;

    private:
        bool m_glfwInitialized = false;
    };
} // namespace UI::TestSupport

