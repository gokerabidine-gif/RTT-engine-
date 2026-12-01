# Android Vulkan Port: Source-Level Gap Audit

Branch: `android-port`
Baseline: `ENGINE`
Purpose: record the exact blockers before changing renderer or gameplay code.

## Result

The current Vulkan code is not yet a drop-in Android renderer. It contains Vulkan device/swapchain code and a generic offscreen mesh path, but the engine's actual editor entry point and established render pipeline remain coupled to GLFW and desktop OpenGL. A minimal Android launcher or a swapchain-clear demo would not constitute a working RTT Android build.

## Verified source evidence

### 1. Window and surface are hard-wired to GLFW

In `rhi/RHIVulkan.cpp`, `RHIVulkan::available()` calls `glfwInit()` and `glfwVulkanSupported()`. `initialize()` creates a `GLFWwindow` with `GLFW_NO_API`, gets instance extensions through `glfwGetRequiredInstanceExtensions()`, and creates the surface with `glfwCreateWindowSurface()`.

The Vulkan function loader also obtains `vkGetInstanceProcAddr` through GLFW. Android must instead use the Android Vulkan loader/NDK declarations, enable `VK_KHR_surface` and `VK_KHR_android_surface`, and create the surface from the current `ANativeWindow` using `vkCreateAndroidSurfaceKHR`. Surface recreation must follow Android window/lifecycle events.

### 2. The public RHI interface exposes the desktop window type

`rhi/RHI.h` forward-declares `GLFWwindow` and exposes `IRHI::window()` as a GLFW window pointer. This prevents an Android backend from being introduced cleanly without first separating native-window ownership from the rendering interface. Keep the existing desktop accessor/implementation available under the desktop build; do not replace it with an Android-only type.

### 3. Vulkan device creation assumes features instead of checking them

The current Vulkan initialization requests Vulkan API 1.3 and enables dynamic rendering, synchronization2, descriptor indexing/update-after-bind features, and timeline semaphores. The inspected path does not query the complete requested feature chain before enabling it. It also selects the first physical device and later uses the selected graphics/present queue family without a clear failure path for zero devices or no compatible queue.

For Android, query physical-device properties, queue families, surface support, swapchain formats/modes, and every required feature before device creation. If a feature is absent, return a precise diagnostic; do not silently lower rendering quality or substitute a different renderer.

### 4. Existing Vulkan scene APIs are not proof of full engine rendering parity

The Vulkan file contains mesh upload/draw helpers and offscreen forward/deferred test paths. However, `rhi/RHI.h` explicitly documents Vulkan as device/swapchain/clear-frame support while scene renderers are progressively ported. The restored `src/editor_main.cpp` explicitly falls back to OpenGL unless `RTT_EDITOR_VULKAN_SWAPCHAIN` is defined, and its UI/viewport integration includes GLFW and OpenGL ImGui backends.

Therefore the current Vulkan backend must not be described as already rendering the complete editor/game world, terrain, materials, lighting, animated characters, and UI at the original quality. Those paths need an explicit integration audit and visual validation.

### 5. Android input and app lifecycle are separate missing work

The editor and input code currently rely on GLFW event polling and keyboard/mouse callbacks. Android requires touch/pointer mapping, back/pause/resume handling, surface-loss handling, and swapchain recreation. These should be adapters that emit the existing engine actions; movement, animation, collision, and physics implementations must remain unchanged.

### 6. Build-system and dependency port remains unimplemented

The existing build is a Linux Makefile with desktop libraries. The inspected branch has no Android Gradle/NDK application project. A valid Android build must define the ARM64 native target, package the original assets and shader binaries, and resolve every native dependency for Android (including Assimp, JsonCpp, curl, audio, Vulkan Memory Allocator, and ImGui backends). A desktop library name or a placeholder manifest is not sufficient.

## Safe implementation sequence

1. Introduce a platform/window abstraction without changing the desktop GLFW implementation.
2. Add an Android NDK Vulkan surface/swapchain backend with explicit lifecycle and resize handling.
3. Add device/extension/feature capability checks and reject unsupported configurations with useful logs.
4. Build a tiny Vulkan present test on Android as a platform test only; label it clearly as such, not as the game.
5. Integrate the actual engine scene/render passes and UI with Vulkan. Track each subsystem separately (static meshes, materials/textures, terrain, skinning/animation, lighting/post-processing, UI).
6. Adapt touch input to existing actions, then package the real application through Gradle/CI.
7. Validate on a physical Android GPU. Compare screenshots and performance at the same render resolution and quality settings before claiming parity.

## Non-regression rules

- Do not modify gameplay, movement, animation, physics, collision, world data, materials, lighting values, or quality presets as part of the platform port.
- Do not add dynamic quality reduction or a lower-quality fallback.
- Do not call a blank-screen/present-only test an APK of the engine.
- Keep all Android work on `android-port`; leave `ENGINE` unchanged.
- Report every commit and build result accurately. No APK is complete until the ARM64 package builds and launches on a real Android device.

## Current status

This file is an engineering audit, not an implementation. It records why the next safe code change must begin at the platform/window boundary and why an APK cannot yet be truthfully produced from the current source without the renderer integration work.
