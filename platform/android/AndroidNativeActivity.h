#pragma once

#include <cstdint>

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

    // NativeActivity glue callback slots are temporarily owned by this bridge.
    // Preserve and restore the prior values when detaching.
    void* m_previousUserData = nullptr;
    void (*m_previousAppCommand)(android_app*, int32_t) = nullptr;
    int32_t (*m_previousInputEvent)(android_app*, AInputEvent*) = nullptr;
};

} // namespace RHI::Android
