# Android Port: Remaining Integration Blockers

Branch: `android-port`

This file records the remaining work based on the checked-in source. It is intentionally explicit: adding an Android manifest or Gradle wrapper alone would produce an APK shell, not a working RTT engine.

## Confirmed blockers

### 1. The active engine renderer is desktop OpenGL

- `renderer/Renderer.h` includes GLAD OpenGL headers and GLFW.
- `renderer/Renderer.cpp` uses OpenGL 4.3 multi-draw-indirect and OpenGL 4.4 persistent mapped buffer functionality.
- The OpenGL RHI requests a desktop OpenGL 4.5 core context.
- Android exposes OpenGL ES, not desktop OpenGL 4.5. A GLES port would require a renderer capability and shader/resource port; silently lowering features or quality is not acceptable.

### 2. The Vulkan backend is not yet the full engine renderer

- The engine RHI comments identify OpenGL as the current full-renderer path and Vulkan as a device/swapchain/clear-frame path.
- `src/editor_main.cpp` explicitly falls back to OpenGL when Vulkan is selected because the complete Vulkan editor scene path is not integrated in that entry point.
- Therefore an Android Vulkan surface alone would not display the existing complete engine world/editor renderer. The Vulkan scene, materials, shaders, resource uploads, and UI need end-to-end integration and parity tests.

### 3. Editor and UI are tied to GLFW + desktop OpenGL

- `editor/imgui_context.cpp` initializes `imgui_impl_glfw` and `imgui_impl_opengl3`.
- `src/editor_main.cpp` obtains a `GLFWwindow*`, queries it with GLFW, and swaps buffers with GLFW.
- The current editor path cannot be launched by Android NativeActivity without a platform-specific window, input, frame, and ImGui backend.

### 4. The existing build is Linux desktop-only

- The Makefile links Linux desktop libraries including GLFW, GL, X11, GLEW, OpenAL, Assimp, JsonCpp, curl, and Vulkan.
- There is no checked-in Android Gradle project, Android manifest, NDK CMake build, or Android native Activity entry point.
- Android dependency builds and asset/shader packaging have not been established.

## Completed groundwork on this branch

- Vulkan initialization has additional physical-device, queue, feature, swapchain extension, surface-format, present-mode, usage, and function-pointer checks.
- InputManager has a platform-neutral event injection path: `initializePlatform()`, `update(float)`, and inject methods for keys, pointer buttons, pointer motion, and scroll.
- InputManager shutdown now clears state and callbacks without a one-time static guard, allowing a later platform lifecycle to initialize it again.
- The desktop GLFW methods remain available. No movement, physics, animation, or quality settings were intentionally changed.

## Required implementation sequence

1. Choose and implement one real Android rendering route:
   - **Preferred if retaining current renderer behavior:** port the renderer and shaders to Android-compatible GLES with explicit feature checks, or
   - complete the Vulkan backend integration for the full engine renderer, materials, resources, and UI.
   Do not claim the existing partial Vulkan backend is already a complete replacement.
2. Add Android NDK platform lifecycle and window/surface management, including pause/resume, surface recreation, resize, and teardown.
3. Add the matching Android ImGui backend and native touch/key adapter; preserve the engine's existing action bindings.
4. Add reproducible ARM64 dependency builds, shader compilation/packaging, asset paths, and a real Android Gradle/NDK app target.
5. Build and run automated tests; then test on an actual Mali device and record graphics, input, and performance results.
6. Only publish an APK after it launches the real engine and renders the real scene. Do not publish a blank launcher or a clear-screen demo as the requested port.

## Validation status

- Source inspection: performed.
- Native input API groundwork: committed, source-inspected only.
- Android NDK compile: not run.
- Android APK: not built.
- Physical-device validation: not run.

No claim of a working Android port or APK is made by this document.
