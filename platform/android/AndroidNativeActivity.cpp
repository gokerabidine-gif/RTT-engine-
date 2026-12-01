#include "AndroidNativeActivity.h"
#include "AndroidInputAdapter.h"
#include "input_manager.h"

#include <android_native_app_glue.h>
#include <android/native_window.h>
#include <android/input.h>
#include <android/looper.h>

#include <utility>

namespace RHI::Android {

NativeActivityBridge::~NativeActivityBridge() {
    detach();
}

bool NativeActivityBridge::attach(android_app* app) {
    if (app == nullptr || (m_app != nullptr && m_app != app)) return false;
    if (m_app == app) return true;

    m_app = app;
    m_previousUserData = app->userData;
    m_previousAppCommand = app->onAppCmd;
    m_previousInputEvent = app->onInputEvent;
    app->userData = this;
    app->onAppCmd = &NativeActivityBridge::onAppCommand;
    app->onInputEvent = &NativeActivityBridge::onInputEvent;
    Input::InputManager::getInstance().initializePlatform();
    return true;
}

int NativeActivityBridge::pollEvents(int timeoutMillis) {
    if (!m_app) return ALOOPER_POLL_ERROR;

    int events = 0;
    android_poll_source* source = nullptr;
    const int result = ALooper_pollOnce(timeoutMillis, nullptr, &events,
                                        reinterpret_cast<void**>(&source));
    if (result >= 0 && source) {
        source->process(m_app, source);
    }
    return result;
}

void NativeActivityBridge::setWindowCallbacks(WindowCreatedCallback onCreated,
                                               WindowDestroyedCallback onDestroyed) {
    m_onWindowCreated = std::move(onCreated);
    m_onWindowDestroyed = std::move(onDestroyed);
    if (m_window && m_onWindowCreated) m_onWindowCreated(m_window);
}

void NativeActivityBridge::detach() {
    if (m_window && m_onWindowDestroyed) m_onWindowDestroyed();
    if (m_app && m_app->userData == this) {
        m_app->userData = m_previousUserData;
        m_app->onAppCmd = m_previousAppCommand;
        m_app->onInputEvent = m_previousInputEvent;
    }
    m_previousUserData = nullptr;
    m_previousAppCommand = nullptr;
    m_previousInputEvent = nullptr;
    if (m_window) {
        ANativeWindow_release(m_window);
        m_window = nullptr;
    }
    m_resumed = false;
    if (m_app) Input::InputManager::getInstance().shutdown();
    m_app = nullptr;
}

int NativeActivityBridge::width() const {
    return m_window ? ANativeWindow_getWidth(m_window) : 0;
}

int NativeActivityBridge::height() const {
    return m_window ? ANativeWindow_getHeight(m_window) : 0;
}

void NativeActivityBridge::onAppCommand(android_app* app, int32_t command) {
    if (!app || !app->userData) return;
    auto* self = static_cast<NativeActivityBridge*>(app->userData);

    switch (command) {
    case APP_CMD_INIT_WINDOW:
        if (self->m_window && self->m_onWindowDestroyed)
            self->m_onWindowDestroyed();
        if (self->m_window) ANativeWindow_release(self->m_window);
        self->m_window = app->window;
        if (self->m_window) {
            ANativeWindow_acquire(self->m_window);
            if (self->m_onWindowCreated) self->m_onWindowCreated(self->m_window);
        }
        break;
    case APP_CMD_TERM_WINDOW:
        // Tear down the Vulkan surface/swapchain before releasing the native
        // window; a VkSurfaceKHR must not outlive its ANativeWindow.
        if (self->m_window && self->m_onWindowDestroyed)
            self->m_onWindowDestroyed();
        if (self->m_window) ANativeWindow_release(self->m_window);
        self->m_window = nullptr;
        break;
    case APP_CMD_RESUME:
        self->m_resumed = true;
        break;
    case APP_CMD_PAUSE:
        self->m_resumed = false;
        // Drop any held native key/touch state so a pause cannot leave a
        // movement or fire action stuck when the activity resumes.
        Input::InputManager::getInstance().initializePlatform();
        break;
    default:
        break;
    }
}

int32_t NativeActivityBridge::onInputEvent(android_app* app, AInputEvent* event) {
    if (!app || !app->userData) return 0;
    return Input::handleAndroidInputEvent(event);
}

} // namespace RHI::Android
