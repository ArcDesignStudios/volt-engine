/**
 * @file window.hpp
 * @brief Definitions of structures and types used in window creation
 */


#pragma once

#include <memory>
#include <string>

struct GLFWwindow;

namespace volt::core {

    // data struct to pass when creating a window
    struct WindowDescriptor {
        int width = 1280;
        int height = 720;
        std::string title;
    };

    // window class
    class Window
    {
        private:
            GLFWwindow* m_window = nullptr;
            std::string m_windowTitle = "";
            Window(GLFWwindow* window, std::string windowTitle);

        public:
            ~Window();
            static std::unique_ptr<Window> create(const WindowDescriptor& dec); // factory method
        
            bool shouldClose() const;
            void pollEvents();

            GLFWwindow* getNativeHandle() const
            {
                return m_window;
            }
    };

}
