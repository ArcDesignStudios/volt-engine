#include "volt/core/input.hpp"
#include "volt/core/window.hpp"

#include <GLFW/glfw3.h>

namespace volt::core {

    void Input::registerWindow(Window* win) {
        if (!win) return;

        GLFWwindow* glfwWin = win->getStandardHandle();
        if (!glfwWin) return;

        // window pointer in GLFW window user ptr
        glfwSetWindowUserPointer(glfwWin, win);

        // reg callbacks using standard C func wraps
        glfwSetKeyCallback(glfwWin, [](GLFWwindow* handle, int key, int, int action, int) {
            auto* window = static_cast<Window*>(glfwGetWindowUserPointer(handle));
            if (window) {
                keyCallback(window, key, action);
            }
        });

        glfwSetMouseButtonCallback(glfwWin, [](GLFWwindow* handle, int button, int action, int) {
            auto* window = static_cast<Window*>(glfwGetWindowUserPointer(handle));
            if (window) {
                mouseButtonCallback(window, button, action);
            }
        });

        glfwSetCursorPosCallback(glfwWin, [](GLFWwindow* handle, double xpos, double ypos) {
            auto* window = static_cast<Window*>(glfwGetWindowUserPointer(handle));
            if (window) {
                cursorPositionCallback(window, xpos, ypos);
            }
        });

        glfwSetScrollCallback(glfwWin, [](GLFWwindow* handle, double xoffset, double yoffset) {
            auto* window = static_cast<Window*>(glfwGetWindowUserPointer(handle));
            if (window) {
                scrollCallback(window, xoffset, yoffset);
            }
        });
    }

    // --- Query Methods ---

    bool Input::getKeyHeld(Window* win, InputKey key) {
        if (!win) return false;
        const auto& keysDown = win->getWindowState().input_state.keysDown;
        auto it = keysDown.find(key);
        return it != keysDown.end() && it->second;
    }

    bool Input::getKeyPressed(Window* win, InputKey key) {
        if (!win) return false;
        const auto& keysPressed = win->getWindowState().input_state.keysPressed;
        auto it = keysPressed.find(key);
        return it != keysPressed.end() && it->second;
    }

    bool Input::getKeyReleased(Window* win, InputKey key) {
        if (!win) return false;
        const auto& keysReleased = win->getWindowState().input_state.keysReleased;
        auto it = keysReleased.find(key);
        return it != keysReleased.end() && it->second;
    }

    bool Input::getMouseButton(Window* win, InputMouseButton button) {
        if (!win) return false;
        size_t index = static_cast<size_t>(button);
        if (index >= 3) return false;
        return win->getWindowState().input_state.mouse.buttonsDown[index];
    }

    bool Input::getMouseButtonPressed(Window* win, InputMouseButton button) {
        if (!win) return false;
        size_t index = static_cast<size_t>(button);
        if (index >= 3) return false;
        return win->getWindowState().input_state.mouse.buttonsPressed[index];
    }

    bool Input::getMouseButtonReleased(Window* win, InputMouseButton button) {
        if (!win) return false;
        size_t index = static_cast<size_t>(button);
        if (index >= 3) return false;
        return win->getWindowState().input_state.mouse.buttonsReleased[index];
    }

    void Input::getMousePosition(Window* win, double& x, double& y) {
        if (!win) { x = 0.0; y = 0.0; return; }
        const auto& mouse = win->getWindowState().input_state.mouse;
        x = mouse.xPosition;
        y = mouse.yPosition;
    }

    void Input::getMouseDelta(Window* win, double& xDelta, double& yDelta) {
        if (!win) { xDelta = 0.0; yDelta = 0.0; return; }
        const auto& mouse = win->getWindowState().input_state.mouse;
        xDelta = mouse.xDelta;
        yDelta = mouse.yDelta;
    }

    void Input::getScrollDelta(Window* win, double& xOffset, double& yOffset) {
        if (!win) { xOffset = 0.0; yOffset = 0.0; return; }
        const auto& mouse = win->getWindowState().input_state.mouse;
        xOffset = mouse.xScrollDelta;
        yOffset = mouse.yScrollDelta;
    }

    // --- Private Callbacks ---

    void Input::keyCallback(Window* win, int key, int action) {
        InputKey engineKey = glfwToEngineKey(key);
        if (engineKey == InputKey::Unknown) return;

        auto& inputState = const_cast<WindowState&>(win->getWindowState()).input_state;

        if (action == GLFW_PRESS) {
            inputState.keysDown[engineKey] = true;
            inputState.keysPressed[engineKey] = true;
        } else if (action == GLFW_RELEASE) {
            inputState.keysDown[engineKey] = false;
            inputState.keysReleased[engineKey] = true;
        }
    }

    void Input::mouseButtonCallback(Window* win, int button, int action) {
        size_t index = 0;
        if (button == GLFW_MOUSE_BUTTON_LEFT) index = 0;
        else if (button == GLFW_MOUSE_BUTTON_RIGHT) index = 1;
        else if (button == GLFW_MOUSE_BUTTON_MIDDLE) index = 2;
        else return;

        auto& mouse = const_cast<WindowState&>(win->getWindowState()).input_state.mouse;

        if (action == GLFW_PRESS) {
            mouse.buttonsDown[index] = true;
            mouse.buttonsPressed[index] = true;
        } else if (action == GLFW_RELEASE) {
            mouse.buttonsDown[index] = false;
            mouse.buttonsReleased[index] = true;
        }
    }

    void Input::cursorPositionCallback(Window* win, double xpos, double ypos) {
        auto& mouse = const_cast<WindowState&>(win->getWindowState()).input_state.mouse;
        mouse.xDelta += xpos - mouse.xPosition;
        mouse.yDelta += ypos - mouse.yPosition;
        mouse.xPosition = xpos;
        mouse.yPosition = ypos;
    }

    void Input::scrollCallback(Window* win, double xoffset, double yoffset) {
        auto& mouse = const_cast<WindowState&>(win->getWindowState()).input_state.mouse;
        mouse.xScrollDelta += xoffset;
        mouse.yScrollDelta += yoffset;
    }

    // --- Key Mapping ---

    InputKey Input::glfwToEngineKey(int glfwKey) {
        switch (glfwKey) {
            case GLFW_KEY_SPACE:         return InputKey::Space;
            case GLFW_KEY_APOSTROPHE:    return InputKey::Apostrophe;
            case GLFW_KEY_COMMA:         return InputKey::Comma;
            case GLFW_KEY_MINUS:         return InputKey::Minus;
            case GLFW_KEY_PERIOD:        return InputKey::Period;
            case GLFW_KEY_SLASH:         return InputKey::Slash;
            case GLFW_KEY_0:             return InputKey::Num0;
            case GLFW_KEY_1:             return InputKey::Num1;
            case GLFW_KEY_2:             return InputKey::Num2;
            case GLFW_KEY_3:             return InputKey::Num3;
            case GLFW_KEY_4:             return InputKey::Num4;
            case GLFW_KEY_5:             return InputKey::Num5;
            case GLFW_KEY_6:             return InputKey::Num6;
            case GLFW_KEY_7:             return InputKey::Num7;
            case GLFW_KEY_8:             return InputKey::Num8;
            case GLFW_KEY_9:             return InputKey::Num9;
            case GLFW_KEY_SEMICOLON:     return InputKey::Semicolon;
            case GLFW_KEY_EQUAL:         return InputKey::Equal;
            case GLFW_KEY_A:             return InputKey::A;
            case GLFW_KEY_B:             return InputKey::B;
            case GLFW_KEY_C:             return InputKey::C;
            case GLFW_KEY_D:             return InputKey::D;
            case GLFW_KEY_E:             return InputKey::E;
            case GLFW_KEY_F:             return InputKey::F;
            case GLFW_KEY_G:             return InputKey::G;
            case GLFW_KEY_H:             return InputKey::H;
            case GLFW_KEY_I:             return InputKey::I;
            case GLFW_KEY_J:             return InputKey::J;
            case GLFW_KEY_K:             return InputKey::K;
            case GLFW_KEY_L:             return InputKey::L;
            case GLFW_KEY_M:             return InputKey::M;
            case GLFW_KEY_N:             return InputKey::N;
            case GLFW_KEY_O:             return InputKey::O;
            case GLFW_KEY_P:             return InputKey::P;
            case GLFW_KEY_Q:             return InputKey::Q;
            case GLFW_KEY_R:             return InputKey::R;
            case GLFW_KEY_S:             return InputKey::S;
            case GLFW_KEY_T:             return InputKey::T;
            case GLFW_KEY_U:             return InputKey::U;
            case GLFW_KEY_V:             return InputKey::V;
            case GLFW_KEY_W:             return InputKey::W;
            case GLFW_KEY_X:             return InputKey::X;
            case GLFW_KEY_Y:             return InputKey::Y;
            case GLFW_KEY_Z:             return InputKey::Z;
            case GLFW_KEY_ESCAPE:        return InputKey::Escape;
            case GLFW_KEY_ENTER:         return InputKey::Enter;
            case GLFW_KEY_TAB:           return InputKey::Tab;
            case GLFW_KEY_BACKSPACE:     return InputKey::Backspace;
            case GLFW_KEY_INSERT:        return InputKey::Insert;
            case GLFW_KEY_DELETE:        return InputKey::Delete;
            case GLFW_KEY_RIGHT:         return InputKey::Right;
            case GLFW_KEY_LEFT:          return InputKey::Left;
            case GLFW_KEY_DOWN:          return InputKey::Down;
            case GLFW_KEY_UP:            return InputKey::Up;
            default:                     return InputKey::Unknown;
        }
    }

}
