#include "volt/core/window.hpp"
#include "volt/core/log.hpp"
#include "GLFW/glfw3.h"

namespace volt::core {

    Window::Window(GLFWwindow* window, std::string windowTitle)
    {
        m_window = window;
        m_windowTitle = windowTitle;

        Logger::log(
            LogType::Info,
            false,
            "Created window of title `{}`",
            windowTitle
        );
    }

    Window::~Window()
    {
        if (m_window) {
            glfwDestroyWindow(m_window);
        }
        Logger::log(LogType::Info, false, "Destroying window of title `{}` ...", m_windowTitle);
        glfwTerminate();
    }

    std::unique_ptr<Window> Window::create(const WindowDescriptor& desc)
    {
        if (!glfwInit()) {
            Logger::log(LogType::Error, true, "GLFW initalization failed");
            return nullptr;
        }

        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API); // set up for bgfx

        GLFWwindow* c_window = glfwCreateWindow(
            desc.width,
            desc.height,
            desc.title.c_str(),
            nullptr,
            nullptr
        );

        if (!c_window) {
            Logger::log(
                LogType::Error,
                false,
                "Creation of window with title `{}` failed",
                desc.title
            );
            glfwTerminate();
            return nullptr;
        }

        return std::unique_ptr<Window>(new Window(c_window, desc.title));
    }

    bool Window::shouldClose() const
    {
        return glfwWindowShouldClose(m_window);
    }

    void Window::pollEvents()
    {
        glfwPollEvents();
    }
    

}
