#include "AndroidInputAdapter.h"
#include "input_manager.h"

#include <android/input.h>
#include <android/keycodes.h>

namespace Input {
namespace {

// InputManager's existing key bindings use GLFW-compatible key values.
// Map the common Android hardware keys without introducing GLFW as an
// Android build dependency. Unknown Android keys are intentionally ignored.
int toEngineKey(int keyCode) {
    switch (keyCode) {
    case AKEYCODE_A: return 65;
    case AKEYCODE_D: return 68;
    case AKEYCODE_S: return 83;
    case AKEYCODE_W: return 87;
    case AKEYCODE_SPACE: return 32;
    case AKEYCODE_ENTER: return 257;
    case AKEYCODE_ESCAPE:
    case AKEYCODE_BACK: return 256;
    case AKEYCODE_TAB: return 258;
    case AKEYCODE_DPAD_UP: return 265;
    case AKEYCODE_DPAD_DOWN: return 264;
    case AKEYCODE_DPAD_LEFT: return 263;
    case AKEYCODE_DPAD_RIGHT: return 262;
    case AKEYCODE_SHIFT_LEFT:
    case AKEYCODE_SHIFT_RIGHT: return 340;
    default: return -1;
    }
}

} // namespace

int handleAndroidInputEvent(const AInputEvent* event) {
    if (!event) return 0;

    InputManager& input = InputManager::getInstance();

    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY) {
        const int key = toEngineKey(AKeyEvent_getKeyCode(event));
        if (key < 0) return 0;

        const int action = AKeyEvent_getAction(event);
        if (action == AKEY_EVENT_ACTION_DOWN) {
            input.injectKeyState(key, true);
            return 1;
        }
        if (action == AKEY_EVENT_ACTION_UP) {
            input.injectKeyState(key, false);
            return 1;
        }
        return 0;
    }

    if (AInputEvent_getType(event) != AINPUT_EVENT_TYPE_MOTION) return 0;

    const int action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
    const size_t pointerIndex =
        static_cast<size_t>((AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)
                            >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);

    // The current engine input model exposes one pointer. Preserve that model
    // by routing the primary Android touch to the existing left-button path.
    switch (action) {
    case AMOTION_EVENT_ACTION_DOWN:
    case AMOTION_EVENT_ACTION_POINTER_DOWN:
        if (pointerIndex != 0) return 0;
        input.injectPointerPosition(AMotionEvent_getX(event, 0),
                                    AMotionEvent_getY(event, 0));
        input.injectPointerButton(MouseButton::LEFT, true);
        return 1;

    case AMOTION_EVENT_ACTION_MOVE:
        if (AMotionEvent_getPointerCount(event) == 0) return 0;
        input.injectPointerPosition(AMotionEvent_getX(event, 0),
                                    AMotionEvent_getY(event, 0));
        return 1;

    case AMOTION_EVENT_ACTION_UP:
    case AMOTION_EVENT_ACTION_POINTER_UP:
    case AMOTION_EVENT_ACTION_CANCEL:
        if (action != AMOTION_EVENT_ACTION_CANCEL && pointerIndex != 0) return 0;
        input.injectPointerButton(MouseButton::LEFT, false);
        return 1;

    default:
        return 0;
    }
}

} // namespace Input
