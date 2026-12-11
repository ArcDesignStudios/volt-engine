/**
 * @file window.hpp
 * @brief Definitions of structures and types used in window creation
 */


#pragma once

#include <memory>
#include <string>

#include "volt/core/input.hpp"

struct GLFWwindow;

namespace volt::core {

    // data struct to pass when creating a window
    struct WindowDescriptor {
        int width = 1280;
        int height = 720;
        std::string title;
    };

    // data struct which contains a window's state
    struct WindowState {
        int width;
        int height;
        std::string title;
        MouseState mouse_state;
        InputState input_state;
    };

    class Window
    {
        private:

            WindowState m_state;
            GLFWwindow* m_handle = nullptr;

            Window(GLFWwindow* window, const WindowDescriptor& desc);

        public:

            ~Window();

            // Creates a Window object with a WindowDescriptor and returns a unique_ptr to the object
            static std::unique_ptr<Window> create(const WindowDescriptor& desc);
        
            // Returns a boolean based on if the window should close, true = yes and false = no
            bool shouldClose() const;

            // Parses events of the window
            void pollEvents();

            // Returns the native OS handle of the parent window
            [[nodiscard]] void* getNativeHandle() const;

            // Returns a data struct contaning the state and the window
            [[nodiscard]] const WindowState& getWindowState() const;
            
            // returns the GLFWwindow* of the window
            [[nodiscard]] GLFWwindow* getStandardHandle() const
            {
                return m_handle;
            }
    };

}
