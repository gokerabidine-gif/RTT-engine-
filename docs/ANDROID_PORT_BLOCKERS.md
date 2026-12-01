# Android Port: Remaining Integration Blockers

Branch: `android-port`

This file records the remaining work based on the checked-in source. It is intentionally explicit: adding an Android manifest or Gradle wrapper alone would produce an APK shell, not a working RTT engine.

## Confirmed blockers

### 1. The active engine renderer is desktop OpenGL

- `test.cpp` requests desktop OpenGL 4.6, then 4.5, and initializes GLAD before the engine main loop.
- `renderer/Renderer.h` includes GLAD OpenGL headers and GLFW.
- `renderer/Renderer.cpp` uses OpenGL 4.3 multi-draw-indirect and OpenGL 4.4 persistent mapped buffer functionality.
- The OpenGL RHI requests a desktop OpenGL 4.5 core context.
- Android exposes OpenGL ES, not desktop OpenGL 4.5. A GLES port would require a renderer capability and shader/resource port; silently lowering features or quality is not acceptable.

### 2. Vulkan scene rendering exists, but the complete engine/editor path is not ported

- `rhi/RHI.h` and `rhi/RHIVulkan.cpp` contain offscreen scene rendering, swapchain scene rendering, and a Vulkan ImGui overlay path. This is more than a clear-frame-only backend.
- However, `test.cpp` still creates a GLFW desktop OpenGL window and GLAD context before entering the engine loop. Its optional `RTT_RHI_SCENE` bridge creates a separate RHI window and only sends a limited `OffscreenScene` subset through it.
- The same bridge explicitly skips still-unported passes (CSM, SSAO, SSR, skybox, bloom) and skips terrain/play-character/HUD overlays under that mode. With `RTT_RHI_SCENE` unset, the existing GL `RenderPipeline` remains active.
- `src/editor_main.cpp` separately falls back to OpenGL when Vulkan is selected because that editor entry point does not integrate the Vulkan scene loop.
- Therefore adding an Android Vulkan surface alone would not launch the complete existing engine/editor experience. The main loop, scene bridge, missing rendering passes, assets/resources, and UI must be integrated and parity-tested before calling this a complete Android port.

### 3. Editor and UI are tied to GLFW + desktop OpenGL

- `editor/imgui_context.cpp` initializes `imgui_impl_glfw` and `imgui_impl_opengl3`.
- `test.cpp` initializes the same desktop ImGui backends and polls/swaps the GLFW window in its main loop.
- `src/editor_main.cpp` obtains a `GLFWwindow*`, queries it with GLFW, and swaps buffers with GLFW.
- The current engine/editor entry points cannot be launched by Android NativeActivity without a platform-specific window, input, frame, and ImGui backend.

### 4. The existing build is Linux desktop-only

- The Makefile links Linux desktop libraries including GLFW, GL, X11, GLEW, OpenAL, Assimp, JsonCpp, curl, and Vulkan.
- There is no checked-in Android Gradle project, Android manifest, NDK CMake build, or Android native Activity entry point.
- Android dependency builds and asset/shader packaging have not been established.


## Main-loop integration detail

The `RTT_RHI_SCENE` experiment in `test.cpp` is not a complete Android route: the process still creates and owns a desktop GLFW/OpenGL context, and the RHI bridge creates another RHI window. The bridge intentionally omits several post-processing passes and terrain/character/HUD overlays. It is a parity/testing seam, not a ready-to-ship Android rendering loop.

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

## Android adapter and RHI contract audit (2026-12-01)

- Added `platform/android/AndroidInputAdapter.h/.cpp` as a first NDK event adapter. It maps a limited set of hardware keys and the primary touch pointer into the platform-neutral InputManager queue. This adapter is not yet connected to an Android NativeActivity or app event loop, and its single-pointer mapping is not a complete game touch-control layout.
- The `IRHI` contract still requires `GLFWwindow*` from `window()`; both `RHIGL` and `RHIVulkan` implement this desktop contract.
- The Vulkan backend obtains Vulkan entry points through `glfwGetInstanceProcAddr`, creates its surface with `glfwCreateWindowSurface`, and creates its window with `glfwCreateWindow`. Android requires a distinct `ANativeWindow`/ `vkCreateAndroidSurfaceKHR` path and Android Vulkan loader integration.
- `src/editor_main.cpp` still obtains `GLFWwindow*` and uses the desktop editor loop. `editor/imgui_context.cpp` still initializes the GLFW + OpenGL3 ImGui backends. These are not replaced by the new NDK input adapter.

### Safe next engineering boundary

Do not add an Android Gradle target that merely packages a placeholder. First introduce a platform-neutral RHI surface/window contract while preserving the existing GLFW desktop implementation, then implement and compile-test the Android Vulkan WSI implementation. Only after the complete scene loop and Android UI backend are connected should the Gradle/NDK application target be added.

## Android Vulkan WSI groundwork


- Added `platform/android/AndroidVulkanSurface.h/.cpp`: an Android-only helper that resolves `vkCreateAndroidSurfaceKHR` from the instance and creates a Vulkan surface from an `ANativeWindow`. It validates null inputs and a missing function pointer. The caller still must enable `VK_KHR_android_surface`, own the Android window lifecycle, and destroy the surface correctly. This helper is not yet wired into `RHIVulkan` or the application loop, and has not been NDK-compiled.


## Editor entry-point audit (2026-12-01)

A focused inspection of `src/editor_main.cpp` confirms that the desktop editor startup is not a viable Android entry point:

- It directly includes GLAD and GLFW headers, plus desktop ImGui GLFW/OpenGL3 backends.
- It creates the RHI using the desktop `initialize(width, height, title)` call, then requires a non-null `GLFWwindow*`.
- It calls `glEnable`, `glfwGetWindowSize`, and `glfwSwapBuffers` in the editor frame hook.
- The UI frame callback passes the GLFW window into viewport UI rendering.
- The entry point uses desktop-only crash/debug facilities such as `execinfo.h` and `cxxabi.h`.

Consequently, the Android app needs a separate native entry point and a platform-specific frame/UI path; trying to compile this editor entry point for Android by adding include guards would not preserve its behavior. The existing desktop editor entry point must remain unchanged during the Android work.

This is source inspection only; no Android compilation or device test has been performed.


## NativeActivity lifecycle groundwork (2026-12-01)

- Added `platform/android/AndroidNativeActivity.h/.cpp` with a small bridge for Android NativeActivity command/input callbacks.
- It acquires the current `ANativeWindow` on `APP_CMD_INIT_WINDOW`, releases it on `APP_CMD_TERM_WINDOW`, tracks pause/resume, exposes current surface dimensions, and forwards NDK input events to the existing Android input adapter.
- Attaching initializes the platform-neutral InputManager event path.
- This bridge owns `android_app::userData`, `onAppCmd`, and `onInputEvent` while attached; it must be integrated by the eventual Android entry point and compiled with the NDK `android_native_app_glue` support source/include path.
- It is lifecycle/input groundwork only. It does not create a Vulkan instance/device/swapchain, run the engine frame loop, connect `RHIVulkan`, or implement touch HUD controls/ImGui Android rendering. It has not been NDK-compiled or device-tested.


## Vulkan backend capability clarification (2026-12-01)

The current source has a Vulkan swapchain scene path (`IRHI::renderFrameScene`) and a Vulkan ImGui overlay path; it is not accurate to describe the entire backend as only a clear-frame presenter. The actual Android blocker is integration: `RHIVulkan.cpp` still includes GLFW, loads Vulkan entry points through `glfwGetInstanceProcAddress`, checks availability through GLFW, creates a GLFW window, obtains GLFW-required instance extensions, and creates its surface with `glfwCreateWindowSurface`. The separate Android surface helper is not called by this backend.

The current editor/test application loop also does not route the complete engine renderer through the Android Vulkan swapchain. The experimental RHI bridge in `test.cpp` is a limited subset and explicitly omits several rendering passes and editor/character/terrain/HUD features. Thus the existing Vulkan scene API is useful groundwork, but it does not establish a complete Android game/editor port or visual parity.

The Android WSI integration must replace the GLFW-specific bootstrap and proc-address source under an Android-only compile path, enable `VK_KHR_android_surface`, create the surface from the acquired `ANativeWindow`, then preserve the existing device/feature/resource/rendering path where the Android GPU supports its required features. The desktop GLFW path must remain intact. This refactor is not yet implemented or compile-verified.

## Android event-pump groundwork


- Extended `NativeActivityBridge` with `pollEvents(timeoutMillis)`, which pumps one `android_native_app_glue` source through `ALooper_pollOnce`. The bridge now also shuts down its native InputManager state on detach. This supplies an event-pump primitive for a future Android main loop; it deliberately does not invent a frame loop or render when the activity is paused/windowless.


## RHI interface boundary

The public `IRHI` initialization contract still accepts a desktop title and exposes `GLFWwindow*`; the current Vulkan implementation also obtains both instance- and device-level Vulkan entry points through GLFW. Therefore an Android port cannot be completed safely by calling the standalone surface helper from an Android activity. The next code phase needs an explicit platform initialization descriptor (desktop GLFW window versus Android `ANativeWindow*`), a platform-neutral window accessor or a separate Android RHI entry, and a Vulkan proc-address loader that uses the Android Vulkan loader on Android while retaining GLFW on desktop.

The existing `IRHI::renderFrameScene` and `renderFrameImGui` APIs should be retained for the Android path where possible: they already represent actual scene and overlay rendering. The missing work is to make their swapchain/window bootstrap platform-independent and drive them from a lifecycle-aware Android frame loop. No rendering quality, physics, or gameplay settings should be reduced as a compatibility shortcut.


## Android Vulkan loader groundwork

Added `platform/android/AndroidVulkanLoader.h/.cpp`. The Android-only helper loads `libvulkan.so` with `dlopen`, resolves the exported `vkGetInstanceProcAddr` with `dlsym`, and intentionally keeps the library loaded for the process lifetime so returned Vulkan function pointers remain valid. The Android surface helper now also accepts an explicit `PFN_vkGetInstanceProcAddr`, allowing a future Android RHI bootstrap to use this loader without relying on global Vulkan prototypes.

These helpers are not yet called by `RHIVulkan.cpp`; that file still uses GLFW for availability probing, function loading, required instance extensions, and surface creation. The Android NDK target must compile the new loader and surface sources and link the platform dynamic-loader library (`dl`). This is loader/surface groundwork only, not a working Android Vulkan backend or APK.


## NativeActivity callback ownership safety

The lifecycle bridge now saves the pre-existing `android_app::userData`, `onAppCmd`, and `onInputEvent` values when attaching, then restores them on detach if the bridge still owns the callback slots. This prevents leaving the glue object with null callbacks or stale bridge userdata after teardown. While attached, the bridge still temporarily owns those slots; it does not chain the previous callbacks. A dedicated Android entry point should therefore attach it before registering any other callbacks that need to run concurrently.
