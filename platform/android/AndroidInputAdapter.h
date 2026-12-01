#pragma once

// Android NDK input adapter.
// This file is compiled only by the Android target; desktop builds do not
// include Android headers or change their existing GLFW input path.
struct AInputEvent;

namespace Input {

// Feed one Android NDK event into the platform-neutral InputManager queue.
// Returns 1 when the event was consumed, 0 when it was not handled.
int handleAndroidInputEvent(const AInputEvent* event);

} // namespace Input
