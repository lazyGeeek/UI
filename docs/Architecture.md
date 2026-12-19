# UI Architecture

This document describes how the UI library is put together: its layers, the
lifetime of its objects, what happens in a frame, and the rules for extending
it. For building and using the library, see the [README](../README.md).

## Purpose and scope

UI is an immediate-mode user interface layer for C++ applications. It wraps
[Dear ImGui](https://github.com/ocornut/imgui) (docking branch) and gives the
application:

- **Panels**: self-contained pieces of UI, drawn once per frame. Any module
  of the application defines its own by deriving from `IPanel`.
- **A canvas**: the ordered set of panels on screen, with an optional dock
  space.
- **Renderers**: an ImGui backend for OpenGL 3 or for Vulkan, on top of GLFW
  or SDL3. Exactly one renderer is built, selected with `UI_USE_VULKAN`, and
  one platform, selected with `UI_PLATFORM`.
- **A manager**: one `UIManager` that owns the ImGui context, the renderer
  and the canvas, and runs the frame. Modules reach it however the
  application decides; UI depends on no service framework.
- **A style editor**: `StyleEditorPanel`, a ready-made panel to choose a
  style preset and edit every style value at run time.

## Layers

```mermaid
flowchart TB
    App["Application"]
    Modules["Application modules"]

    subgraph UI["UI library"]
        Manager["UIManager"]
        Canvas["Canvas"]
        subgraph Panels["Panels"]
            IPanel["IPanel (interface)"]
            WindowPanel["WindowPanel (private, src/)"]
        end
        subgraph Renderers["Renderers"]
            IRenderer["IRenderer (interface)"]
            OpenGL["OpenGLRenderer"]
            Vulkan["VulkanRenderer"]
        end
        subgraph Styling["Styling"]
            ApplyStyle["ApplyStyle"]
            StyleEditor["StyleEditorPanel"]
        end
    end

    subgraph ThirdParty["Third party (compiled into libUI)"]
        ImGui["Dear ImGui core"]
        ImplGlfw["imgui_impl_glfw or imgui_impl_sdl3"]
        ImplGL["imgui_impl_opengl3"]
        ImplVk["imgui_impl_vulkan"]
    end

    Platform["UI::Platform glue (src/platform)"]
    GLFW["GLFW or SDL3 (shared library, provided by the build)"]
    VulkanSDK["Vulkan loader"]

    App -->|"creates, Render()"| Manager
    Modules -->|"GetCanvas().AddPanel()"| Canvas
    Modules -.derive.-> IPanel
    Manager --> Canvas
    Manager --> IRenderer
    Manager --> Styling
    Canvas --> IPanel
    WindowPanel --> IPanel
    StyleEditor --> WindowPanel
    StyleEditor --> ApplyStyle
    OpenGL -.implements.-> IRenderer
    Vulkan -.implements.-> IRenderer
    OpenGL --> Platform
    OpenGL --> ImplGL
    Vulkan --> Platform
    Platform --> ImplGlfw
    Vulkan --> ImplVk
    Panels --> ImGui
    ImplGlfw --> GLFW
    ImplVk --> VulkanSDK
```

| Layer | Namespace | Responsibility |
| --- | --- | --- |
| Manager | `UI` | Owns the ImGui context, the renderer and the canvas; runs a frame; fonts, layout file, docking. |
| Canvas | `UI` | Thread-safe ordered list of panels; optional dock space over the main viewport. |
| Panels | `UI::Panels` | `IPanel`, the base of every panel. `WindowPanel` is private, used by UI's own panels. |
| Renderers | `UI::Renderers` | `IRenderer` contract and the OpenGL and Vulkan implementations. |
| Platform | `UI::Platform` | The window type (`NativeWindow`) and private glue to ImGui's GLFW or SDL3 backend, including SDL3's event watch. |
| Styling | `UI::Styling` | Built-in ImGui styles, the custom dark style, and `StyleEditorPanel`. |

## Source layout

```
include/ui/
├── ui_manager.hpp             UIManager, EFontError
├── canvas.hpp                 Canvas
├── non_copyable.hpp           NonCopyable: deletes copy and move
├── panels/
│   └── panel.hpp              IPanel: base of every panel (Draw, id, enabled flag)
├── renderers/
│   ├── renderer.hpp           IRenderer: the backend interface
│   ├── opengl_renderer.hpp    OpenGLRenderer, OpenGLRendererInit
│   └── vulkan_renderer.hpp    VulkanRenderer, VulkanRendererInit
└── styling/
    ├── style.hpp              EStyle, AllStyles, ApplyStyle, ToString
    └── style_editor_panel.hpp StyleEditorPanel
src/                           One .cpp per header, same tree, plus private headers:
└── panels/window_panel.hpp    WindowPanel, WindowPanelSettings, ToImGuiWindowFlags
tests/                         GoogleTest suite, same tree, plus support/
```

Every public header lives under `include/ui/` and is included as
`"ui/<path>.hpp"`. A source file has the same path under `src/`, and its tests
the same path under `tests/` with a `_tests.cpp` suffix.

## Object model and ownership

```mermaid
classDiagram
    class NonCopyable {
        <<no copy, no move>>
    }
    class UIManager {
        -ImGuiContext* m_context
        -unique_ptr~IRenderer~ m_renderer
        -Canvas m_canvas
        +Render()
        +GetCanvas() Canvas&
        +LoadFont(id, file, size) expected~void, EFontError~
        +EnableDocking(bool)
    }
    class Canvas {
        -mutex m_mutex
        -vector~shared_ptr~IPanel~~ m_panels
        +CreatePanel~T~(args...) shared_ptr~T~
        +AddPanel(panel) bool
        +RemovePanel(panel) bool
        +Draw()
    }
    class IPanel {
        <<abstract>>
        +Draw()*
        +GetId() string_view
        +IsEnabled() bool
        +SetEnabled(bool)
    }
    class WindowPanel {
        <<private>>
        +Draw() final
        #DrawContent()
    }
    class StyleEditorPanel {
        +Draw() final
        +SelectPreset(EStyle)
    }
    class StatsPanel {
        <<a module's panel>>
        +Draw()
    }
    class IRenderer {
        <<interface>>
        +Init()
        +Shutdown()
        +NewFrame()
        +RenderDrawData(ImDrawData*)
        +ReloadFonts()
    }
    class OpenGLRenderer
    class VulkanRenderer {
        +SetCommandBuffer(VkCommandBuffer)
        +SetMinImageCount(uint32_t)
    }

    NonCopyable <|-- UIManager
    NonCopyable <|-- Canvas
    NonCopyable <|-- IPanel
    NonCopyable <|-- IRenderer
    UIManager *-- IRenderer : owns
    UIManager *-- Canvas : owns
    Canvas o-- IPanel : shares
    IPanel <|-- WindowPanel
    IPanel <|-- StatsPanel
    IPanel <|-- StyleEditorPanel
    StyleEditorPanel *-- WindowPanel : owns (pimpl)
    IRenderer <|.. OpenGLRenderer
    IRenderer <|.. VulkanRenderer
```

- **The application owns the manager**, directly or through whatever
  service mechanism it uses, and gives the canvas (or the manager) to the
  modules that add panels.
- **`UIManager` owns its renderer** (`std::unique_ptr`) **and its canvas** (by
  value). The renderer's backend state lives inside the ImGui context, so the
  two must be created and destroyed together, in order. There is one canvas
  for the whole application: modules add their panels to it.
- **Panels are shared** (`std::shared_ptr`). The module that made a panel
  keeps a handle to change it (title, visibility, its own data) while the
  canvas draws it. Removing a panel from the canvas only drops the canvas's
  reference.
- **Panels, canvases, renderers and the manager are not copyable or movable.**
  They have identity: ImGui IDs, backend registrations and pointers held by
  other objects. Each derives from `UI::NonCopyable`, which deletes the copy
  and move operations; its constructor and destructor are protected, so it is
  only ever a base class.
- **Borrowed handles.** The window (`GLFWwindow*` or `SDL_Window*`), the
  SDL GL context and every Vulkan handle in
  `VulkanRendererInit` belong to the application and must outlive the
  renderer. The only Vulkan object UI creates is the descriptor pool for ImGui
  textures, which `VulkanRenderer` owns.

## Lifetime

```mermaid
sequenceDiagram
    participant App
    participant M as UIManager
    participant R as IRenderer
    participant G as ImGui

    App->>R: construct (validates the init struct)
    App->>M: construct(renderer, layoutFile)
    M->>G: CreateContext()
    M->>R: Init()
    Note over R: GLFW / SDL3 backend + OpenGL3 / Vulkan backend
    alt Init() throws
        M->>G: DestroyContext()
        M-->>App: rethrow
    end
    Note over App,M: modules: GetCanvas().AddPanel(...)
    App->>M: ~UIManager()
    M->>M: release panels and fonts
    M->>R: Shutdown()
    M->>G: DestroyContext() (writes the layout file)
```

`UIManager` makes its context current at the start of every public method, so
calls stay correct if the application uses other ImGui contexts. ImGui
backends keep global state, though, so only one `UIManager` should exist at a
time.

The manager must be destroyed before the window and the graphics device it
borrows. If the application keeps it in a service locator, it must remove it
from there during shutdown, not leave it to static destruction.

**Threads.** Only the canvas is shared between threads: `GetCanvas()`, adding
and removing panels and `IPanel::SetEnabled()` can be called from any thread.
`Render()`, and every other method that touches ImGui, runs on the thread that
renders the UI.

## The frame

`UIManager::Render()` runs a complete ImGui frame:

```mermaid
sequenceDiagram
    participant App
    participant M as UIManager
    participant R as IRenderer
    participant G as ImGui
    participant C as Canvas
    participant P as Panels

    App->>M: Render()
    opt fonts were loaded since the last frame
        M->>R: ReloadFonts()
    end
    M->>R: NewFrame()
    Note over R: backend NewFrame + platform NewFrame (input, display size)
    M->>G: NewFrame()
    M->>C: Draw()
    C->>G: DockSpaceOverViewport() (if dock space and docking enabled)
    C->>C: copy the panel list (under the lock)
    loop each enabled panel, in order
        C->>P: Draw()
        P->>G: Begin / content / End
    end
    M->>G: Render()
    M->>R: RenderDrawData(GetDrawData())
```

Rules that keep the frame safe:

- **Panels may change the canvas while it draws.** `Canvas::Draw()` copies the
  panel list under its mutex and draws the copy without holding it, so a panel
  (or another thread) can add or remove panels, including the one being
  drawn; the change shows on the next frame. A panel removed during the frame
  stays alive until the copy is released.
- **Fonts change between frames only.** ImGui locks the font atlas during a
  frame. `LoadFont()` adds a font to the atlas and marks fonts dirty;
  `SetFontSize()` only records a new scale and asks for a rebuild. At the
  start of the next `Render()`, the manager rebuilds the atlas if asked (ImGui's
  font, then every loaded font from its file, at size × scale rounded to whole
  pixels, and `io.FontDefault` pointed at the new copy of the font in use),
  then has the renderer re-upload it. So a panel may change the font size
  while it draws, as the style editor's "Font size" field does.
- **New windows are measured before they are shown.** ImGui hides a window
  without a size on its first frame, so its first visible frame is the second
  one.

### OpenGL

`OpenGLRenderer` expects the window's OpenGL context to be current when
`Render()` is called. The application swaps buffers afterwards.
`ReloadFonts()` destroys the backend's device objects; the next `NewFrame()`
recreates them, font texture included.

### Vulkan

`VulkanRenderer` records into a command buffer that the application gives it
for each frame, inside the render pass passed at init:

```cpp
vkCmdBeginRenderPass(commandBuffer, &passInfo, VK_SUBPASS_CONTENTS_INLINE);
// ... the scene ...
vulkanRenderer.SetCommandBuffer(commandBuffer);
uiManager.Render();
vkCmdEndRenderPass(commandBuffer);
```

- The command buffer is used for one frame only. `RenderDrawData()` throws
  `std::logic_error` if none was set, so a forgotten call fails loudly instead
  of recording into a stale buffer.
- `ReloadFonts()` waits for the device to be idle, then uploads the atlas.
- `SetMinImageCount()` is for swap chain recreation. In this ImGui version
  `ImGui_ImplVulkan_SetMinImageCount()` asserts when the count changes, and
  `ImGui_ImplVulkan_Shutdown()` also releases the main viewport's platform
  data. So the renderer waits for the device to be idle, then shuts down and
  re-initializes both the Vulkan and the platform backends, keeping its descriptor
  pool.
- `Shutdown()` waits for the device to be idle before it destroys anything.

## Panels

`IPanel` is the class every panel derives from, publicly. It holds what the
canvas needs from any panel, so a module implements only `Draw()`:

- `Draw()`, pure virtual: the panel's ImGui calls for one frame.
- `GetId()`: a stable, unique ID, given at construction.
- `IsEnabled()`/`SetEnabled()`: an atomic flag; the canvas skips disabled
  panels.

`WindowPanel` uses the template method pattern on top of it: its `Draw()` is
`final`, opens the window and calls `DrawContent()`, which the derived class
overrides:

```
Canvas::Draw()
└── if panel->IsEnabled(): panel->Draw()
    ├── custom IPanel:  Draw() override      ← all ImGui calls are the module's
    └── WindowPanel*:   Begin("<title>###<id>")
                        └── DrawContent()    ← derived class
                        End()

* private: reached through StyleEditorPanel::Draw()
```

- **IDs.** Each panel gets `##panel_<n>` from an atomic counter. `WindowPanel`
  passes `"<title>###panel_<n>"` to `ImGui::Begin()`, so ImGui identifies the
  window by its ID only: the title can change without losing the window's
  position, size or docking, and the layout file stores `[Window][###panel_<n>]`.
- **Deferred requests.** `WindowPanel::SetPosition()`, `SetSize()` and
  `Focus()` are applied on the next frame through `SetNextWindow*()`, and only
  once, so the user can move the window afterwards.
- **Reported state.** `IsHovered()`, `IsFocused()`, `IsAppearing()`,
  `GetPosition()` and `GetSize()` return what ImGui reported during the last
  frame the window was drawn.
- **Open and close.** The close button and `Close()` go through the same path,
  and `SetOnOpen()`/`SetOnClose()` callbacks fire only when the state changes.

### Adding a panel

A panel for one module lives in that module:

1. Derive publicly from `IPanel`.
2. Implement `Draw()`. Keep every ImGui `Begin*` paired
   with its `End*`. Use `GetId()` in ImGui labels (`"Title" + GetId()`) so two
   instances of the panel don't share ImGui state.
3. Add it with `GetCanvas().AddPanel(...)` (or `CreatePanel<T>(...)`) on the
   manager and keep the `shared_ptr` if the module changes or removes it later.

A panel type that several modules need belongs in UI: put the header in
`include/ui/panels/`, the source in `src/panels/` and the tests in
`tests/panels/`. The build picks them up automatically.

**Public and private headers.** Only `include/ui/` is public. Headers that
only UI's own code needs, like `WindowPanel`, live in `src/` (the `UI` target
adds it as a private include directory). A public header must not include
them, so a public class that uses one holds it behind a pointer to a class
defined in its `.cpp` file, as `StyleEditorPanel` does. The tests add `src/`
too, so private classes are still tested.

### Style editor panel

`Styling::StyleEditorPanel` takes the `UIManager` whose canvas draws it (for
`GetFontSize()`/`SetFontSize()`), derives from `IPanel` and owns a private
`WindowPanel` subclass (defined in its `.cpp` file) that provides the window:
title, close button, docking, position and size. The window's content is a
"Font size" field (applied on Enter or -/+, so typing "16" does not rebuild
the fonts at 1 px first), a preset combo (every `EStyle`, from `AllStyles` and `ToString()`) followed by ImGui's
`ShowStyleEditor()`. The panel keeps its own reference `ImGuiStyle`: it is
taken from the current style the first time the panel is drawn, and replaced
each time a preset is chosen, so ImGui's "Revert Ref" returns to the last
preset. `SelectPreset()` only records the choice; it is applied inside the
next `Draw()`, on the render thread, like a click in the combo. A closed
panel applies nothing until it is opened.

## Renderers

`IRenderer` hides which graphics API draws ImGui. Each implementation is a
platform backend (GLFW or SDL3, through `src/platform`) paired with a renderer
backend. A build contains exactly
one of them: `UI_USE_VULKAN=ON` builds `VulkanRenderer`, `OFF` builds
`OpenGLRenderer`. Only the selected renderer's source, header, ImGui backend
and tests are compiled, and only the Vulkan build links the Vulkan loader.
Each renderer header starts with an `#error` guard, so code that includes the
renderer that was not built gets a message instead of a link error. Both implementations
validate their init struct in the constructor (`std::invalid_argument`) and
throw `std::runtime_error` from `Init()` when ImGui fails, undoing any partial
initialization first. `Shutdown()` is idempotent and also runs from the
destructor.

### Platforms

`UI_PLATFORM` (`GLFW` or `SDL3`) selects which ImGui platform backend is
compiled, which of `src/platform/glfw_backend.cpp` and `sdl3_backend.cpp` is
built, and the public definition `UI_PLATFORM_GLFW` or `UI_PLATFORM_SDL3`.
`ui/platform.hpp` maps `UI::Platform::NativeWindow` to `GLFWwindow` or
`SDL_Window`, so the renderers' init structs name the right window type and
need no casts.

The two libraries deliver input differently. GLFW has per-window callbacks,
which ImGui installs (and chains) when `InstallCallbacks` is true. SDL has one
event queue that the application drains. To keep the same contract, the SDL3
glue adds an event watch (`SDL_AddEventWatch`) when `InstallCallbacks` is
true: SDL calls it for every event as the event is queued, so ImGui sees the
input whatever loop the application uses (including the Window library's
`SDL3::PollEvents()`). The watch:

- carries the ImGui context it was created for, and makes it current while
  it forwards the event, then restores the previous one;
- ignores events queued from threads other than the main one, because ImGui
  is not thread-safe;
- is removed in `Shutdown()`, before the backend, so no event reaches a
  destroyed context.

With `InstallCallbacks` false, the application calls
`ImGui_ImplSDL3_ProcessEvent()` itself.

### Adding a renderer

1. Implement `IRenderer` in `include/ui/renderers/<name>_renderer.hpp` and
   `src/renderers/<name>_renderer.cpp`.
2. Turn the boolean `UI_USE_VULKAN` into a single choice (for example a
   `UI_RENDERER` cache string with the values `OpenGL`, `Vulkan` and the new
   one). Then add the ImGui backend source to `UI_IMGUI_SOURCES` in
   `cmake/UIThirdParty.cmake` for that choice, exclude the other renderers'
   files (see `UI_UNUSED_RENDERER` in `CMakeLists.txt`), and give the new
   renderer its own `UI_USE_<NAME>` definition and header guard.
3. Add tests that use a real device when one is available, and skip with
   `UI_SKIP_WITHOUT_GPU` otherwise.

## Build structure

```mermaid
flowchart LR
    Zip["thirdparty/imgui-*.zip"] -->|build_dependencies.py| Staged["thirdparty/include/imgui"]
    Staged --> ImGuiObj["ui_imgui (OBJECT library)"]
    Glfw["UI::platform (GLFW or SDL3): parent target, binary folder + include path, or find_package"] --> LibUI
    ImGuiObj -->|objects| LibUI["libUI (SHARED)"]
    Src["src/*.cpp"] --> LibUI
    LibUI --> Tests["ui_tests"]
    GTest["GoogleTest (FetchContent)"] --> Tests
```

- **One ImGui per process.** ImGui and its backends are compiled once, as an
  object library, and linked into `libUI` only. Consumers get the include
  directories but not the objects, so the application, UI and the tests share
  ImGui's global state (`GImGui`). With `CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS`,
  the ImGui API is exported from the DLL on Windows too.
- **Strictness applies to UI's code only.** `UI_STRICT` (on when UI is the
  top-level project) turns warnings into errors and runs clang-tidy in Debug
  builds on the `UI` and `ui_tests` targets. Third-party code is compiled
  without warnings and included as system headers.
- **One renderer per build.** `UI_USE_VULKAN` (default `OFF`) selects Vulkan
  or OpenGL 3. The public definition `UI_USE_VULKAN` or `UI_USE_OPENGL` tells
  consumers which one. A parent project sets it to its window's graphics API,
  so the window and the UI agree.
- **Subproject friendly.** As a subdirectory of another project, UI skips the
  tool checks, the output directory setup and its tests, and uses the parent
  project's settings.
- **No other dependencies.** UI needs only ImGui, GLFW or SDL3 and, for the Vulkan
  renderer, the Vulkan loader. Application-specific glue (such as registering
  the manager with a service locator) lives in the application.
- **GLFW comes from outside.** ImGui's GLFW backend must call the same GLFW
  that created the window, so UI does not bundle one. `cmake/UIGlfw.cmake`
  resolves `UI::glfw` from a parent's `glfw` target, else from the library in
  the build's binary output folder (its `$<CONFIG>` expanded for
  `find_library()`) with the headers from CMake's search path
  (`UI_GLFW_INCLUDE_DIR`, `CMAKE_INCLUDE_PATH`, `CMAKE_PREFIX_PATH`), else from
  an installed GLFW (`find_package(glfw3)`, as in CI). UI names no other
  project: a parent that ships GLFW copies the library into its binary folder
  before adding UI and puts the headers' folder on `CMAKE_INCLUDE_PATH`.
  `UI` links it publicly; the ImGui object library only takes its headers.
- **SDL3 comes from outside too.** `cmake/UISdl3.cmake` resolves SDL3 the same
  way: a parent's `SDL3::SDL3` target (the Window library's SDL3 branch
  defines one), the library in the binary folder with `UI_SDL3_INCLUDE_DIR`,
  or `find_package(SDL3)`. Whichever platform is chosen, `UI::platform` names
  its target (an alias to the real target, since an alias cannot point at
  another alias).

## Testing strategy

| Level | What | Needs |
| --- | --- | --- |
| Unit | Panels, canvas (including concurrent use), styling, the style editor panel, and `UIManager`, through `ImGuiFixture` (a headless ImGui context), `MockRenderer` (records renderer calls) and the test panels `FunctionPanel` and `ContentPanel<T>`. | Nothing |
| Integration | `OpenGLRenderer` with a hidden window (GLFW or SDL3, through `PlatformFixture`) and an OpenGL 3.3 core context. | Display (SDL3: none, the offscreen driver), OpenGL driver |
| Integration | SDL3 only: the event watch gives queued events to ImGui, is not added without `InstallCallbacks`, and is removed with the manager. | OpenGL driver |
| Integration | `VulkanRenderer` drawing into an offscreen image (`VulkanOffscreen`); the test reads the pixels back to check what was drawn. | Display, Vulkan device |

Integration tests skip themselves without a display or GPU. With SDL3 the
tests run with `SDL_VIDEO_DRIVER=offscreen` (EGL, no window on screen); set
`UI_TEST_VIDEO_DRIVER` to `x11` or `wayland` to use a real display. CI runs them
under Xvfb with Mesa's software drivers (llvmpipe and lavapipe) and sets
`UI_TESTS_REQUIRE_GPU=1`, which turns those skips into failures. The ASan
preset loads LeakSanitizer suppressions for graphics drivers from
`tests/sanitizers/lsan.supp`. Those suppressions match library names, so
the drivers must still be loaded when LeakSanitizer reports at exit. In ASan
builds the test executable therefore defines a no-op `dlclose()`
(`tests/support/keep_libraries_loaded.cpp`), which keeps the Vulkan loader
from unloading drivers and layers when an instance is destroyed.

## Known constraints

- **Docking must be enabled before the first frame.** ImGui asserts when
  docking is turned on between the first and the second frame. Call
  `UIManager::EnableDocking(true)` before the first `Render()`.
- **Fonts leave the atlas only when it is rebuilt.** `UnloadFont()` forgets
  the ID (and resets the default font if it was that one); the glyphs stay
  until `SetFontSize()` rebuilds the atlas or the manager is destroyed.
- **Single viewport.** Multi-viewport (`ImGuiConfigFlags_ViewportsEnable`) is
  not supported by the renderers.
- **One manager at a time.** The ImGui backends keep global state.
- **Destroy the manager before the window.** It borrows the window and the
  graphics device; a manager left in a static (for example a service locator)
  would be destroyed after them.
