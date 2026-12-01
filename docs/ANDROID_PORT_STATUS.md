# Android Port Status

Target branch: `android-port`
Source branch: `ENGINE`

## Scope protection

This port must not intentionally alter gameplay rules, character movement, animation selection, physics, collision behavior, world assets, material definitions, lighting values, or quality presets. Platform-specific work belongs behind platform/rendering interfaces. Any unavoidable visual or performance difference on Android must be measured and reported, not hidden by silently lowering quality.

## Verified blockers in the current source

- The build is a Linux Makefile build. It links GLFW, desktop OpenGL (`-lGL`), X11, GLEW, OpenAL, Assimp, JsonCpp, curl, and Vulkan.
- `rhi/RHIGL.cpp` creates a GLFW desktop window and explicitly requests an OpenGL 4.5 core context.
- `src/editor_main.cpp` obtains a `GLFWwindow*`, initializes the GLFW/OpenGL ImGui backends, uses desktop GL state calls, polls GLFW window dimensions, and swaps GLFW buffers.
- `rhi/RHI.h` exposes `GLFWwindow*` in the RHI interface, so the platform/window abstraction is not yet platform-neutral.
- `renderer/Renderer.cpp` uses desktop OpenGL features including persistent buffer storage (OpenGL 4.4), multi-draw indirect, and sync objects. A GLES build cannot simply reuse this implementation unchanged.
- The current editor entry point explicitly falls back from Vulkan to OpenGL unless `RTT_EDITOR_VULKAN_SWAPCHAIN` is defined. The Vulkan RHI itself uses GLFW window creation and GLFW surface helpers; this is not an Android NativeActivity/VkAndroidSurfaceKHR path.
- Input currently uses GLFW keyboard/mouse callbacks. Android touch and lifecycle events have no implementation in the inspected input manager.
- The repository has no Android Gradle project, AndroidManifest, NDK CMake project, or Android entry point on the inspected branch.

## Required port stages

1. Add an Android application shell (Gradle, manifest, NDK toolchain, ARM64 ABI, NativeActivity or GameActivity entry point) and package the original assets.
2. Introduce a platform-window/input boundary so Android surface lifecycle and touch events do not leak into gameplay code. Keep desktop GLFW behavior intact.
3. Implement Vulkan Android instance extensions and Android surface creation, swapchain lifecycle, resize/orientation handling, and device feature checks.
4. Integrate the engine's scene renderer with the Vulkan backend. This is the major unresolved engineering task: the existing renderer and editor UI are currently desktop OpenGL/GLFW-centric. Do not claim Vulkan support for the complete game until the full scene, shaders, resources, and UI are actually routed through it.
5. Add touch controls as an input adapter to the existing gameplay actions; do not rewrite movement or physics to make the controls work.
6. Build ARM64 APKs in CI, run automated tests, then validate on a physical Android GPU. Record unsupported features and image/performance differences before declaring completion.

## Acceptance checks

- The original desktop `ENGINE` branch remains unchanged.
- Android build uses ARM64 and Vulkan Android surface/swapchain.
- Existing movement, animation, physics, collision, world, and asset code is reused rather than replaced with simplified substitutes.
- No automatic quality reduction or gameplay simplification is introduced.
- A successful Gradle/NDK build and a real device launch are both required before calling the APK complete.

## Current state

This document records source inspection only. It is not an Android implementation and no APK has been built yet.

## Additional Vulkan backend audit

The existing Vulkan backend is a useful starting point, but it is not an Android port yet:

- `rhi/RHIVulkan.cpp` includes GLFW and uses `glfwInit`, `glfwVulkanSupported`, `glfwCreateWindow`, `glfwGetRequiredInstanceExtensions`, `glfwCreateWindowSurface`, and GLFW framebuffer-size queries. Android must instead obtain and track an Android native window and create a `VkSurfaceKHR` using the Android surface extension.
- Instance creation currently asks GLFW for its extension list and hardcodes Vulkan API 1.3. Android needs explicit Android WSI extensions and a runtime API/extension/feature check.
- Device creation requests Vulkan 1.2 descriptor-indexing/update-after-bind features and Vulkan 1.3 dynamic-rendering/synchronization2 plus timeline semaphores. The android-port branch now queries these requested features and rejects unsupported devices with diagnostics; device/driver compatibility still needs an NDK build and physical-device test.
- The android-port branch now checks for zero physical devices, verifies a graphics+present queue, and checks swapchain extension/surface format/present-mode/usage support. Activity pause/resume and surface recreation remain unimplemented.
- The Vulkan backend has offscreen scene-rendering and swapchain-scene APIs, but the existing main editor/engine entry points and many engine render systems still call desktop GL directly. A working Vulkan swapchain is therefore not proof that the full RTT world renderer has been ported.
- The current Vulkan source describes parts of its shader/data path as GLSL 4.6/bindless. Shader compilation, descriptor limits, texture indexing, compute dispatch limits, and memory behavior must be validated against the actual Android GPU before claiming feature parity.


## Native input groundwork (android-port branch)

The android-port branch now has a platform-neutral input-event path in editor/input_manager.h/.cpp:

- initializePlatform() initializes the input manager without a GLFW window.
- update(float deltaSeconds) advances input state without polling GLFW or reading the GLFW clock.
- injectKeyState, injectPointerButton, injectPointerPosition, and injectScroll queue native events.
- Queued events are applied after the previous-frame snapshot, preserving press/release edges and held-key timing.
- The existing desktop initialize(GLFWwindow*) and no-argument update() remain available; the desktop path still polls GLFW and uses its clock.

This is only an input-core seam. There is not yet an Android AInputEvent/MotionEvent adapter, Android ImGui backend, native Activity loop, or ANativeWindow Vulkan surface. No gameplay bindings or movement/physics code were changed. The change has been inspected in source but has not been compiled or tested.

## Immediate next implementation boundary

Do not add a placeholder Android launcher that merely clears the screen. The first code change should be a separately testable Android Vulkan platform backend (surface lifecycle + swapchain + resize/pause/resume), with the desktop GLFW backend left untouched. It should be merged into the engine only after it builds against the NDK and passes a device-side surface/present test. Full scene rendering and touch-action mapping follow as separate stages.

## Main-loop audit update

A deeper read of `test.cpp` shows the Vulkan experiment is not yet a standalone Android path: the engine still creates a desktop GLFW/OpenGL context first, and the optional `RTT_RHI_SCENE` path creates a separate RHI window while rendering only a limited scene subset. It skips CSM/SSAO/SSR/skybox/bloom and terrain/play-character/HUD overlays in that mode. The Vulkan RHI does contain offscreen and swapchain scene-rendering APIs plus ImGui Vulkan support, but the full engine loop is not integrated through them. See `docs/ANDROID_PORT_BLOCKERS.md` for the verified breakdown.
