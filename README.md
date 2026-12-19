# UI

[![CI](https://github.com/lazyGeeek/UI/actions/workflows/ci.yml/badge.svg)](https://github.com/lazyGeeek/UI/actions/workflows/ci.yml)

A C++23 shared library that wraps [Dear ImGui](https://github.com/ocornut/imgui)
(docking branch) into the user interface layer: panels, a canvas with
an optional dock space, and an **OpenGL 3** or **Vulkan** renderer, chosen at
build time, on top of [GLFW](https://www.glfw.org/) or
[SDL3](https://libsdl.org/), also chosen at build time.

---

## Table of Contents

- [Overview](#overview)
- [Requirements](#requirements)
- [Getting Started](#getting-started)
  - [1. Build Third-Party Dependencies](#1-build-third-party-dependencies)
  - [2. Configure and Build](#2-configure-and-build)
  - [3. Choose the Renderer: OpenGL or Vulkan](#3-choose-the-renderer-opengl-or-vulkan)
  - [Choose the Platform: GLFW or SDL3](#choose-the-platform-glfw-or-sdl3)
  - [4. Run Tests](#4-run-tests)
- [Usage](#usage)
  - [1. Create the UIManager](#1-create-the-uimanager)
  - [2. Add Panels from Any Module](#2-add-panels-from-any-module)
  - [3. Menu Bars](#3-menu-bars)
  - [4. Style Editor Panel](#4-style-editor-panel)
  - [Vulkan](#vulkan)
  - [Fonts, Styles, Docking and Layout](#fonts-styles-docking-and-layout)
  - [Sharing the UIManager](#sharing-the-uimanager)
- [Configuration](#configuration)
- [Project Structure](#project-structure)
- [Continuous Integration](#continuous-integration)
- [Dependencies](#dependencies)

---

## Overview

The application creates one `UIManager`. Any module of the program defines
its own panels by deriving from `IPanel` and adds them to the manager's
canvas. Every frame, the manager
draws the canvas.

```mermaid
flowchart LR
    App["Application"] -->|"creates, Render()"| Manager["UIManager"]
    Modules["Application modules"] -->|"GetCanvas().AddPanel()"| Canvas
    Manager --> Canvas["Canvas"]
    Manager --> Renderer["IRenderer: OpenGL or Vulkan"]
    Canvas --> Panels["IPanel: your panels, StyleEditorPanel"]
```

| Type | Header | Role |
| --- | --- | --- |
| `UI::UIManager` | `ui/ui_manager.hpp` | Owns the ImGui context, the renderer and the canvas; renders a frame. |
| `UI::Canvas` | `ui/canvas.hpp` | Ordered panels, optional dock space; panels can be added from any thread. |
| `UI::Panels::IPanel` | `ui/panels/panel.hpp` | The panel interface: derive from it and implement `Draw()`. |
| `UI::NonCopyable` | `ui/non_copyable.hpp` | Base that deletes copy and move; used by panels, the canvas, renderers and the manager. |
| `UI::Renderers::IRenderer` | `ui/renderers/renderer.hpp` | The backend interface. |
| `UI::Renderers::OpenGLRenderer` | `ui/renderers/opengl_renderer.hpp` | OpenGL 3 backend, on GLFW or SDL3. |
| `UI::Renderers::VulkanRenderer` | `ui/renderers/vulkan_renderer.hpp` | Vulkan backend, on GLFW or SDL3. |
| `UI::Platform::NativeWindow` | `ui/platform.hpp` | The window type of the platform: `GLFWwindow` or `SDL_Window`. |
| `UI::Styling::ApplyStyle` | `ui/styling/style.hpp` | ImGui styles and a custom dark style. |
| `UI::Styling::StyleEditorPanel` | `ui/styling/style_editor_panel.hpp` | A window to pick a style preset and edit every style value. |

Design and internals are described in [docs/Architecture.md](docs/Architecture.md).

---

## Requirements

| Tool | Version |
| --- | --- |
| **CMake** | ≥ 3.25 |
| **C++ compiler** | Clang with C++23 support (CI: Clang 21), including sanitizer and coverage runtimes for those presets |
| **clang-tidy** | Any recent version; runs in Debug builds |
| **Build generator** | Ninja |
| **Python** | 3.x, for the dependency script |
| **Vulkan SDK / loader** | Only with `UI_USE_VULKAN=ON` |
| **GLFW** | 3.3+ with `UI_PLATFORM=GLFW` (default), not bundled: from the build's binary folder plus an include path, an installed GLFW (`libglfw3-dev`), or a parent's `glfw` target; see [GLFW](#glfw) |
| **SDL3** | 3.2+ with `UI_PLATFORM=SDL3`, not bundled: a parent's `SDL3::SDL3` target, the build's binary folder plus an include path, or an installed SDL3; see [SDL3](#sdl3) |

GoogleTest is downloaded automatically when tests are enabled, unless it is
already installed.

---

## Getting Started

### 1. Build Third-Party Dependencies

From the project root:

```sh
python3 thirdparty/build_dependencies.py   # Windows: python thirdparty\build_dependencies.py
```

The script unpacks ImGui from `thirdparty/imgui-1.91.9b-docking.zip`
(docking branch, 1.91.9b) into `thirdparty/include/imgui`: sources, backends and fonts
(`misc/fonts`). ImGui is compiled into `libUI`. The script exits with a
non-zero code when a step fails.

#### GLFW

GLFW is not bundled: the build that includes UI provides it, so that the
window and the UI share one GLFW. When configuring, UI takes the first of
these and prints which one it uses (`-- UI uses GLFW ...`):

1. A `glfw` target that the parent project defines before adding UI.
2. The GLFW library in the build's **binary output folder** (where the build
   puts its shared libraries, e.g. `bin/x86_64/linux/Debug`), with the headers
   found through CMake's usual search: `UI_GLFW_INCLUDE_DIR`, then
   `CMAKE_INCLUDE_PATH` and `CMAKE_PREFIX_PATH`, then the system folders.
3. An installed GLFW 3.3+, through `find_package(glfw3)`: for example
   `sudo apt install libglfw3-dev`, or `-Dglfw3_DIR=<dir>`.

A parent project that already ships GLFW uses the second way: it copies
`libglfw` into its binary folder before adding UI, and puts the headers'
folder on `CMAKE_INCLUDE_PATH` (see [As a Subproject](#as-a-subproject)).
To build UI on its own, either install GLFW, or copy the library into UI's
binary folder for the preset (for example `bin/x86_64/linux/Debug-tests`) and
pass the headers:

```sh
cmake --preset tests -DUI_GLFW_INCLUDE_DIR=/path/to/glfw/include
```

If none is found, configuring stops with a message listing these options and
the binary folder it searched.

#### SDL3

With `UI_PLATFORM=SDL3`, SDL3 is not bundled either, for the same reason. UI
takes the first of these (`-- UI uses SDL3 ...`):

1. An `SDL3::SDL3` target that the parent defines before adding UI. The SDL3
   branch of [Window](https://github.com/lazyGeeek/Window) defines it, so
   adding Window first is enough.
2. The SDL3 library in the build's binary output folder, with the headers
   found through `UI_SDL3_INCLUDE_DIR`, `CMAKE_INCLUDE_PATH` or
   `CMAKE_PREFIX_PATH`.
3. An installed SDL 3.2+, through `find_package(SDL3)`: for example
   `sudo apt install libsdl3-dev` (Ubuntu 25.04+), or `-DSDL3_DIR=<dir>`.

```sh
cmake --preset tests -DUI_PLATFORM=SDL3 -DUI_SDL3_INCLUDE_DIR=/path/to/sdl/include
```

### 2. Configure and Build

UI uses [CMake presets](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html):

```sh
cmake --preset debug
cmake --build --preset debug
```

| Preset | Build type | Purpose |
| --- | --- | --- |
| `debug` | Debug | Everyday development (strict warnings, clang-tidy) |
| `release` | Release | Optimized build, without clang-tidy |
| `tests` | Debug | Unit tests |
| `asan` | Debug | Unit tests with ASan and UBSan |
| `tsan` | Debug | Unit tests with TSan |
| `coverage` | Debug | Unit tests with coverage data |

Binaries go to `bin/<arch>/<os>/<config>`, for example `bin/x86_64/linux/Debug`.
Test and instrumented builds add a suffix (`Debug-tests`, `Debug-asan`, ...), so
presets don't overwrite each other's files.

### 3. Choose the Renderer: OpenGL or Vulkan

UI is built with **exactly one** renderer, selected by the `UI_USE_VULKAN`
option. The default is OpenGL. Every preset accepts the option.

**OpenGL** (default; no Vulkan SDK needed):

```sh
cmake --preset debug -DUI_USE_VULKAN=OFF
cmake --build --preset debug
```

**Vulkan** (needs the Vulkan SDK, or `libvulkan-dev` on Linux):

```sh
cmake --preset debug -DUI_USE_VULKAN=ON
cmake --build --preset debug
```

The same works for a release build (`--preset release`) and for tests
(`--preset tests`, then `ctest --preset tests`); only the selected renderer's
tests are built. The configure output shows the choice:
`-- UI renderer: Vulkan`.

The option is stored in the build folder's CMake cache, so it sticks until you
pass it again. To switch, re-run the configure command with the other value.

The library then contains only that renderer:

| `UI_USE_VULKAN` | Renderer class | Header | Compile definition |
| --- | --- | --- | --- |
| `OFF` | `UI::Renderers::OpenGLRenderer` | `ui/renderers/opengl_renderer.hpp` | `UI_USE_OPENGL` |
| `ON` | `UI::Renderers::VulkanRenderer` | `ui/renderers/vulkan_renderer.hpp` | `UI_USE_VULKAN` |

The compile definition is passed on to everything that links to `UI`, so
application code can select the matching renderer:

```cpp
#ifdef UI_USE_VULKAN
#include "ui/renderers/vulkan_renderer.hpp"
#else
#include "ui/renderers/opengl_renderer.hpp"
#endif
```

Including the other renderer's header stops the build with a message saying
how to reconfigure.

### Choose the Platform: GLFW or SDL3

`UI_PLATFORM` picks the windowing library ImGui's platform backend (input,
cursor, clipboard, display size) talks to: `GLFW` (default) or `SDL3`. Either
works with either renderer. The renderers' `Window` field is a
`UI::Platform::NativeWindow*`: a `GLFWwindow*` or an `SDL_Window*`.

| | GLFW | SDL3 |
| --- | --- | --- |
| Window | `GLFWwindow*` | `SDL_Window*` |
| OpenGL context | the window's | `OpenGLRendererInit::GLContext` = the `SDL_GLContext` |
| `InstallCallbacks = true` | ImGui installs GLFW callbacks (chained to yours) | UI adds an SDL event watch that gives every event to ImGui as it is queued; poll events as usual |
| `InstallCallbacks = false` | call the `ImGui_ImplGlfw_*Callback` functions | call `ImGui_ImplSDL3_ProcessEvent(&event)` for each event |

With SDL3, events pushed from threads other than the main one are not given
to ImGui. The watch is removed when the renderer shuts down.

### 4. Run Tests

```sh
cmake --preset tests
cmake --build --preset tests
ctest --preset tests
```

The renderer tests open a hidden window and need a display and a GPU driver.
Without one they are skipped. Set `UI_TESTS_REQUIRE_GPU=1` to make them fail
instead. On a headless Linux machine, run them under Xvfb with Mesa's software
drivers:

```sh
sudo apt install xvfb mesa-vulkan-drivers libgl1-mesa-dri
UI_TESTS_REQUIRE_GPU=1 xvfb-run -a ctest --preset tests
```

With the `coverage` preset, turn the `.gcda` files into a report with
[gcovr](https://gcovr.com):

```sh
gcovr --gcov-executable "llvm-cov gcov" --filter src/ build/coverage
```

---

## Usage

Link against the `UI` target (alias `UI::UI`) and include headers from
`include/`. ImGui's headers come with it, so panels can call ImGui
directly.

### 1. Create the UIManager

The application creates the renderer for its window and one `UIManager`, then
renders it every frame. This example uses OpenGL (`UI_USE_VULKAN=OFF`); the
window's OpenGL context must be current when the UI renders. For Vulkan, see
[Vulkan](#vulkan).

```cpp
#include "ui/renderers/opengl_renderer.hpp"
#include "ui/ui_manager.hpp"

#include <GLFW/glfw3.h>

void RunOpenGL(GLFWwindow* window) // UI_PLATFORM=GLFW
{
    // The second argument is the layout file (optional).
    UI::UIManager ui{std::make_unique<UI::Renderers::OpenGLRenderer>(
                         UI::Renderers::OpenGLRendererInit{
                             .Window = window, .GlslVersion = "#version 410"}),
                     "Configs/layout.ini"};

    // Give ui (or ui.GetCanvas()) to the parts that add panels (see step 2).

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        // ... render the scene ...
        ui.Render();
        glfwSwapBuffers(window);
    }
} // ui is destroyed here, before the window
```

With SDL3 (`UI_PLATFORM=SDL3`), pass the GL context too:

```cpp
#include <SDL3/SDL.h>

void RunOpenGL(SDL_Window* window, SDL_GLContext context)
{
    UI::UIManager ui{std::make_unique<UI::Renderers::OpenGLRenderer>(
        UI::Renderers::OpenGLRendererInit{.Window = window,
                                          .GLContext = context,
                                          .GlslVersion = "#version 410"})};

    for (bool running = true; running;) {
        // ImGui already saw each event through UI's event watch.
        for (SDL_Event event; SDL_PollEvent(&event);)
            running = event.type != SDL_EVENT_QUIT;
        ui.Render();
        SDL_GL_SwapWindow(window);
    }
}
```

Things to know about the manager:

- **Destroy it before the window and the graphics device**: it borrows them.
- **One at a time.** ImGui's backends keep global state, so create one
  `UIManager` only. To reach it from anywhere, see
  [Sharing the UIManager](#sharing-the-uimanager).
- **Not copyable or movable.** `UIManager` derives from `UI::NonCopyable`;
  keep it in place or behind a pointer.
- **Threads.** `GetCanvas()` and the canvas can be used from any thread.
  `Render()` and the other methods (fonts, styles, docking, layout) must run
  on the thread that renders the UI.

### 2. Add Panels from Any Module

A panel is any class that derives publicly from `UI::Panels::IPanel` and
implements `Draw()` with ImGui calls. Write it in the module it belongs to,
then add it to the manager's canvas (`ui.GetCanvas()`):

```cpp
#include "ui/canvas.hpp"
#include "ui/panels/panel.hpp"

#include <imgui.h>

#include <memory>
#include <string>

// For example in the module that renders the scene.
class StatsPanel : public UI::Panels::IPanel
{
  public:
    void Draw() override
    {
        // GetId() starts with "##": the window shows "Stats" and has an ID
        // unique to this panel.
        const std::string label = "Stats" + std::string{GetId()};
        ImGui::SetNextWindowBgAlpha(0.35f);
        if (ImGui::Begin(label.c_str(), nullptr,
                         ImGuiWindowFlags_NoDecoration |
                             ImGuiWindowFlags_AlwaysAutoResize))
            ImGui::Text("%.1f FPS",
                        static_cast<double>(ImGui::GetIO().Framerate));
        ImGui::End();
    }
};

std::shared_ptr<StatsPanel> AddStatsPanel(UI::Canvas& canvas)
{
    return canvas.CreatePanel<StatsPanel>();
}
```

- `CreatePanel<T>(args...)` constructs a panel and adds it; `AddPanel()` adds
  one you already made. Keep the returned `std::shared_ptr` to change or
  remove the panel later with `RemovePanel()`.
- Panels are drawn in the order they were added, once per frame, between
  `ImGui::NewFrame()` and `ImGui::Render()`.
- `SetEnabled(false)` hides a panel without removing it.
- Panels can be added and removed from any thread, and also by a panel while
  it is drawn; the change takes effect on the next frame.
- `IPanel` derives from `UI::NonCopyable`, so panels can't be copied or
  moved: the canvas and your code share them through `std::shared_ptr`.

### 3. Menu Bars

The application's main menu bar is a panel like any other: derive from
`IPanel` and open and close the menu bar in `Draw()`. Here the menu toggles a
custom window panel:

```cpp
#include "ui/canvas.hpp"
#include "ui/panels/panel.hpp"

#include <imgui.h>

#include <memory>
#include <string>
#include <utility>

class InspectorPanel : public UI::Panels::IPanel
{
  public:
    void Draw() override
    {
        if (!Opened)
            return;
        const std::string label = "Inspector" + std::string{GetId()};
        if (ImGui::Begin(label.c_str(), &Opened))
            ImGui::TextUnformatted("Hello");
        ImGui::End();
    }

    bool Opened = true;
};

class MainMenu : public UI::Panels::IPanel
{
  public:
    explicit MainMenu(std::shared_ptr<InspectorPanel> inspector)
        : m_inspector(std::move(inspector))
    {}

    void Draw() override
    {
        if (!ImGui::BeginMainMenuBar())
            return;
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Inspector", nullptr, &m_inspector->Opened);
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }

  private:
    std::shared_ptr<InspectorPanel> m_inspector;
};

void AddEditorPanels(UI::Canvas& canvas)
{
    auto inspector = canvas.CreatePanel<InspectorPanel>();
    canvas.CreatePanel<MainMenu>(inspector);
}
```

### 4. Style Editor Panel

`UI::Styling::StyleEditorPanel` is a ready-made window for changing the style
and the font size while the application runs. Add it like any other panel,
giving it the manager:

```cpp
#include "ui/styling/style_editor_panel.hpp"

void AddStyleEditor(UI::UIManager& ui)
{
    const auto editor =
        ui.GetCanvas().CreatePanel<UI::Styling::StyleEditorPanel>(ui);
    editor->SetSize({420.0f, 600.0f});
    editor->SelectPreset(UI::Styling::EStyle::CustomDark); // optional
}
```

- **Font size** sets the size of the UI font in pixels: type a value and
  press Enter, or use **-** and **+**. It calls `UIManager::SetFontSize()`.
- **Preset** applies one of the `EStyle` styles (ImGui Classic, Dark, Light, or
  Custom Dark) and makes it the reference style.
- Below it is ImGui's style editor, for every size, rounding and color.
  **Revert Ref** goes back to the reference style, **Save Ref** makes the
  current values the reference, and **Export** copies the colors to the
  clipboard as code, e.g. to paste into `src/styling/style.cpp`.
- `SelectPreset()` chooses a preset from code; it is applied the next time the
  panel is drawn. `GetPreset()` returns the preset last chosen.
- It is a dockable window with a close button: `Open()`, `Close()`,
  `IsOpened()`, `SetPosition()` and `SetSize()` control it. The changes apply
  to the whole UI.

### Vulkan

Requires `UI_USE_VULKAN=ON`. The application owns the instance, device, swap
chain and render pass. The UI records into the frame's command buffer, inside
that render pass.

```cpp
#include "ui/renderers/vulkan_renderer.hpp"
#include "ui/ui_manager.hpp"

void RunVulkan(const UI::Renderers::VulkanRendererInit& init)
{
    auto renderer = std::make_unique<UI::Renderers::VulkanRenderer>(init);
    UI::Renderers::VulkanRenderer& vulkan = *renderer;
    UI::UIManager ui{std::move(renderer)};

    // Every frame, between vkCmdBeginRenderPass() and vkCmdEndRenderPass()
    // of init.RenderPass:
    //     vulkan.SetCommandBuffer(commandBuffer);
    //     ui.Render();
    //
    // After recreating the swap chain with a new minimum image count:
    //     vulkan.SetMinImageCount(newMinImageCount);
    static_cast<void>(vulkan);
} // ui is destroyed here, before the device
```

`VulkanRendererInit` takes the window (`GLFWwindow*` or `SDL_Window*`), the
instance's `ApiVersion` (optional), `VkInstance`,
`VkPhysicalDevice`, `VkDevice`, queue family and queue, `VkRenderPass` and
subpass, and the swap chain's image counts (at least 2). The constructor
throws `std::invalid_argument` for a missing handle. `Render()` throws
`std::logic_error` if no command buffer was set for the frame.

### Fonts, Styles, Docking and Layout

On the render thread, usually right after creating the manager:

```cpp
void ConfigureUi(UI::UIManager& ui)
{
    ui.EnableDocking(true);              // before the first Render()
    ui.GetCanvas().SetDockspace(true);   // dock space over the main viewport
    ui.ApplyStyle(UI::Styling::EStyle::CustomDark);

    if (auto loaded = ui.LoadFont("body", "Fonts/Roboto-Medium.ttf", 16.0f))
        ui.UseFont("body");
    else if (loaded.error() == UI::EFontError::FileNotFound)
        ; // handle the missing file

    ui.SetFontSize(16.0f); // pixels, for the font in use

    ui.LoadLayout("Configs/default_layout.ini"); // e.g. "reset layout"
}
```

Layout saving is on when the manager was given a layout file (the second
constructor argument). `LoadFont()` returns
`std::expected<void, UI::EFontError>` (`AlreadyLoaded`, `FileNotFound`,
`InvalidSize`, `LoadFailed`). Loaded fonts are uploaded to the GPU before the
next frame.

`SetFontSize()` sets the size of the font in use (ImGui's own font is 13 px)
and scales every other font by the same factor, rounded to whole pixels;
sizes from 6 to 96 px are accepted. ImGui cannot resize fonts in place, so the
font atlas is rebuilt and uploaded again before the next frame, which also
drops unloaded fonts. Calling it from a panel while it draws is fine. ImGui ships some fonts, which the dependency script copies to
`thirdparty/include/imgui/misc/fonts`.

### Sharing the UIManager

UI doesn't depend on any service framework and has no global instance. The
application decides how other parts of the program reach the manager: pass
`UIManager&` (or just `Canvas&`, to add panels) to them, or register the
manager with the application's own service locator, for example by deriving a
service class from both the locator's service interface and `UI::UIManager`.

Whatever holds it, destroy the manager before the window and the graphics
device it borrows. A manager left in a static or in a locator that is only
cleaned up at program exit would be destroyed after them, so remove it
explicitly during shutdown.

---

## Configuration

| CMake option | Default | Description |
| --- | --- | --- |
| `UI_USE_VULKAN` | `OFF` | `ON`: build the Vulkan renderer (needs the Vulkan SDK). `OFF`: build the OpenGL 3 renderer. |
| `UI_PLATFORM` | `GLFW` | `GLFW` or `SDL3`: the windowing library ImGui attaches to; see [Choose the Platform](#choose-the-platform-glfw-or-sdl3). |
| `UI_SDL3_INCLUDE_DIR` | empty | Folder containing `SDL3/SDL.h`, a hint for when the SDL3 library comes from the binary folder; see [SDL3](#sdl3). |
| `UI_TEST_VIDEO_DRIVER` | `offscreen` | SDL3 only: the video driver the tests use (`offscreen` needs no display). |
| `UI_GLFW_INCLUDE_DIR` | empty | Folder containing `GLFW/glfw3.h`, a hint for when the GLFW library comes from the binary folder; see [GLFW](#glfw). |
| `UI_STRICT` | `ON` when top-level | Warnings as errors; clang-tidy in Debug. |
| `BUILD_TESTING` | `OFF` | Build the GoogleTest suite (set by the test presets). |
| `ENABLE_ASAN` / `ENABLE_TSAN` / `ENABLE_COVERAGE` | `OFF` | Instrumentation (set by the presets). |

Exactly one of the public compile definitions `UI_USE_VULKAN` and
`UI_USE_OPENGL`, and one of `UI_PLATFORM_GLFW` and `UI_PLATFORM_SDL3`, is set
for code that links to `UI`.

### As a Subproject

A parent project adds UI with `add_subdirectory(UI)`. As a subproject, UI
uses the parent's compiler, generator and output directories, doesn't build
its tests, and doesn't enforce `UI_STRICT` unless the parent sets it.

Before adding UI, the parent:

- sets `UI_USE_VULKAN` to the graphics API of its window, so that the window
  and the UI agree;
- sets `UI_PLATFORM` to its window's library;
- provides GLFW or SDL3, the same one its window uses: a `glfw` or
  `SDL3::SDL3` target, or the library in its binary output folder with the
  headers' folder on `CMAKE_INCLUDE_PATH` (see [GLFW](#glfw), [SDL3](#sdl3)).

```cmake
set(UI_USE_VULKAN ON CACHE BOOL "" FORCE)
list(APPEND CMAKE_INCLUDE_PATH "${GLFW_INCLUDE_DIR}") # folder with GLFW/glfw3.h
add_subdirectory(UI)
target_link_libraries(MyApp PRIVATE UI::UI)
```

With the SDL3 branch of Window, which defines `SDL3::SDL3`:

```cmake
add_subdirectory(Window)
set(UI_PLATFORM SDL3 CACHE STRING "" FORCE)
add_subdirectory(UI)
```

---

## Project Structure

```
UI/
├── .github/workflows/ci.yml   CI: build, clang-tidy, tests (+ASan, coverage), formatting
├── cmake/
│   ├── UICheckTools.cmake          Checks for Ninja, Clang, clang-tidy, runtimes
│   ├── UIOutputDirectories.cmake   bin/<arch>/<os>/<config>
│   ├── UIProjectOptions.cmake      Warnings, clang-tidy, sanitizers, coverage
│   ├── UIRemoveCoverageData.cmake  Deletes stale .gcda files before linking
│   ├── UIGlfw.cmake                Finds GLFW (parent target, binary folder, installed)
│   ├── UISdl3.cmake                Finds SDL3 (parent target, binary folder, installed)
│   └── UIThirdParty.cmake          ImGui object library, Vulkan
├── docs/Architecture.md       Design and internals
├── include/ui/                Public headers
│   ├── ui_manager.hpp, canvas.hpp, non_copyable.hpp, platform.hpp
│   ├── panels/                IPanel
│   ├── renderers/             IRenderer, OpenGLRenderer, VulkanRenderer
│   └── styling/               Styles, StyleEditorPanel
├── src/                       Implementation (mirrors include/ui) and private headers
│   ├── panels/window_panel.hpp  WindowPanel: private window used by StyleEditorPanel
│   └── platform/              ImGui platform backend glue: GLFW or SDL3 (event watch)
├── tests/                     GoogleTest suite (mirrors src)
│   ├── sanitizers/lsan.supp   LeakSanitizer suppressions for drivers
│   └── support/               ImGui/platform (GLFW or SDL3) fixtures, mock renderer, test panels, Vulkan offscreen target
├── thirdparty/                Dependency archives and build script
├── CMakeLists.txt
└── CMakePresets.json
```

New `.cpp` files in `src/` and `tests/` are picked up automatically.

---

## Continuous Integration

[`.github/workflows/ci.yml`](.github/workflows/ci.yml) runs on Ubuntu 24.04
with Clang 21:

| Job | What it does |
| --- | --- |
| `tests` | Debug build with clang-tidy and `-Werror`; all tests under Xvfb, renderer tests included (Mesa llvmpipe and lavapipe). |
| `asan` | The same, under ASan and UBSan. |
| `coverage` | The same, with coverage; the HTML report is uploaded as an artifact. |
| `release` | Optimized build. |
| `clang-format` | Checks formatting against `.clang-format`. |

The `tests`, `asan`, `coverage` and `release` jobs run once per renderer
(`UI_USE_VULKAN=OFF` and `ON`) on GLFW; `tests` and `asan` also run per
renderer on SDL3.

CI installs GLFW from `libglfw3-dev` and builds SDL3 from source (Ubuntu
24.04 has no SDL3 package); the dependency script only unpacks ImGui.

---

## Dependencies

| Dependency | Version | Role |
| --- | --- | --- |
| [Dear ImGui](https://github.com/ocornut/imgui) | 1.91.9b (docking) | Immediate-mode UI, compiled into `libUI` |
| [GLFW](https://www.glfw.org/) | 3.3+ | Platform backend with `UI_PLATFORM=GLFW`; not bundled, see [GLFW](#glfw) |
| [SDL3](https://libsdl.org/) | 3.2+ | Platform backend with `UI_PLATFORM=SDL3`; not bundled, see [SDL3](#sdl3) |
| [Vulkan SDK](https://vulkan.lunarg.com/) | 1.3+ | Vulkan renderer (only with `UI_USE_VULKAN=ON`) |
| [GoogleTest](https://github.com/google/googletest) | 1.17.0 | Unit tests (`FetchContent`) |
