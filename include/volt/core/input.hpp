#pragma once

#include <array>
#include <unordered_map>

struct GLFWwindow;

namespace volt::core {

    // forward declare    
    class Window; 

    enum class InputKey {
        Unknown = 0,
        Space, Apostrophe, Comma, Minus, Period, Slash,
        Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
        Semicolon, Equal, A, B, C, D, E, F, G, H, I, J, K, L, M,
        N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
        Escape, Enter, Tab, Backspace, Insert, Delete,
        Right, Left, Down, Up,
        Count
    };

    enum class InputMouseButton {
        Left = 0,
        Right,
        Middle,
        Count
    };

    struct MouseState {
        double xPosition = 0.0;
        double yPosition = 0.0;
        double xDelta = 0.0;
        double yDelta = 0.0;
        double xScrollDelta = 0.0;
        double yScrollDelta = 0.0;
        
        std::array<bool, 3> buttonsDown{};
        std::array<bool, 3> buttonsPressed{};
        std::array<bool, 3> buttonsReleased{};
    };

    struct InputState {
        std::unordered_map<InputKey, bool> keysDown;
        std::unordered_map<InputKey, bool> keysPressed;
        std::unordered_map<InputKey, bool> keysReleased;

        MouseState mouse;

        void clearFrameDeltas() {
            keysPressed.clear();
            keysReleased.clear();

            mouse.xDelta = 0.0;
            mouse.yDelta = 0.0;
            mouse.xScrollDelta = 0.0;
            mouse.yScrollDelta = 0.0;
            
            mouse.buttonsPressed.fill(false);
            mouse.buttonsReleased.fill(false);
        }
    };

    class Input {
    public:
        static bool getKeyHeld(Window* win, InputKey key); 
        static bool getKeyPressed(Window* win, InputKey key);
        static bool getKeyReleased(Window* win, InputKey key);

        static bool getMouseButton(Window* win, InputMouseButton button);
        static bool getMouseButtonPressed(Window* win, InputMouseButton button);
        static bool getMouseButtonReleased(Window* win, InputMouseButton button);

        static void getMousePosition(Window* win, double& x, double& y);
        static void getMouseDelta(Window* win, double& xDelta, double& yDelta);
        static void getScrollDelta(Window* win, double& xOffset, double& yOffset);

        static void registerWindow(Window* win);

    private:
        static void keyCallback(Window* win, int key, int action);
        static void mouseButtonCallback(Window* win, int button, int action);
        static void cursorPositionCallback(Window* win, double xpos, double ypos);
        static void scrollCallback(Window* win, double xoffset, double yoffset);

        static InputKey glfwToEngineKey(int glfwKey);
    };

}
