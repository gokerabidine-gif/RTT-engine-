#pragma once

#include <cstdint>
#include <functional>

struct AInputEvent;

// Android NativeActivity lifecycle bridge. Compile only in the Android NDK
// target together with android_native_app_glue.c.
struct android_app;
struct ANativeWindow;

namespace RHI::Android {

// Installs the bridge callbacks on android_app. The bridge acquires/releases
// the native window as Android creates/destroys it. It does not create a
// Vulkan device or run the engine loop.
class NativeActivityBridge {
public:
    NativeActivityBridge() = default;
    ~NativeActivityBridge();

    NativeActivityBridge(const NativeActivityBridge&) = delete;
    NativeActivityBridge& operator=(const NativeActivityBridge&) = delete;

    bool attach(android_app* app);
    void detach();

    // Called on the NativeActivity event thread. onDestroyed runs BEFORE the
    // bridge releases its ANativeWindow, so the renderer can destroy its
    // VkSurfaceKHR/swapchain while the native window is still valid.
    // onCreated runs after the bridge has acquired the new window.
    using WindowCreatedCallback = std::function<void(ANativeWindow*)>;
    using WindowDestroyedCallback = std::function<void()>;
    void setWindowCallbacks(WindowCreatedCallback onCreated,
                            WindowDestroyedCallback onDestroyed);

    // Pump one android_native_app_glue event. The caller owns frame pacing and
    // must render only while resumed() and window() are both valid.
    int pollEvents(int timeoutMillis);

    ANativeWindow* window() const { return m_window; }
    int width() const;
    int height() const;
    bool resumed() const { return m_resumed; }

private:
    static void onAppCommand(android_app* app, int32_t command);
    static int32_t onInputEvent(android_app* app, AInputEvent* event);

    android_app* m_app = nullptr;
    ANativeWindow* m_window = nullptr;
    bool m_resumed = false;
    WindowCreatedCallback m_onWindowCreated;
    WindowDestroyedCallback m_onWindowDestroyed;

    // NativeActivity glue callback slots are temporarily owned by this bridge.
    // Preserve and restore the prior values when detaching.
    void* m_previousUserData = nullptr;
    void (*m_previousAppCommand)(android_app*, int32_t) = nullptr;
    int32_t (*m_previousInputEvent)(android_app*, AInputEvent*) = nullptr;
};

} // namespace RHI::Android
