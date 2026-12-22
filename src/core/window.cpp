#include <cstdint>

#include "volt/core/window.hpp"
#include "volt/core/log.hpp"

// enable platform specfic getters for glfw
#if defined(_WIN32)
    #define GLFW_EXPOSE_NATIVE_WIN32
#elif defined(__APPLE__)
    #define GLFW_EXPOSE_NATIVE_COCOA
#elif defined(__linux__)
    #define GLFW_EXPOSE_NATIVE_X11
    // #define GLFW_EXPOSE_NATIVE_WAYLAND // uncomment if targeting Wayland
#endif

#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

namespace volt::core {

    Window::Window(GLFWwindow* window, const WindowDescriptor& desc)
    {
        m_handle = window;
        
        // Set up state
        m_state.title  = desc.title;
        m_state.width = desc.width;
        m_state.height = desc.height;

        // pass this instance pointer to glfw
        glfwSetWindowUserPointer(m_handle, this);

        // update m_state automatically when the window resizes
        glfwSetFramebufferSizeCallback(m_handle, [](GLFWwindow* win, int width, int height) {
            auto* self = static_cast<Window*>(glfwGetWindowUserPointer(win));
            if (self) {
                self->m_state.width = static_cast<uint32_t>(width);
                self->m_state.height = static_cast<uint32_t>(height);
            }
        });

        Logger::log(
            LogType::Info,
            false,
            "Created window of title `{}` with dimensions {}x{}",
            m_state.title,
            m_state.width,
            m_state.height
        );
    }

    Window::~Window()
    {
        if (m_handle) {
            glfwDestroyWindow(m_handle);
        }
        Logger::log(LogType::Info, false, "Destroyed window of title `{}` ...", m_state.title);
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

        return std::unique_ptr<Window>(new Window(c_window, desc));
    }

    bool Window::shouldClose() const
    {
        return glfwWindowShouldClose(m_handle);
    }

    void Window::pollEvents()
    {
        m_state.input_state.clearFrameDeltas();
        glfwPollEvents();
    }

    void* Window::getNativeHandle() const
    {
        if (!m_handle) {
            return nullptr;
        }

        #if defined(_WIN32)
            return static_cast<void*>(glfwGetWin32Window(m_handle));
        #elif defined(__APPLE__)
            return static_cast<void*>(glfwGetCocoaWindow(m_handle));
        #elif defined(__linux__)
            return reinterpret_cast<void*>(glfwGetX11Window(m_handle));
        #else
            return nullptr;
        #endif
    }

    const WindowState& Window::getWindowState() const
    {
        return m_state;
    }
}
