/**
 * @file renderer.hpp
 * @brief Definitions of structures and types used in renderer creation
 */


#pragma once

#include <cstdint>
#include <memory>

// forward declares

struct GLFWwindow;

namespace volt::core {
    class Window;
    struct WindowState;
}

namespace volt::graphics {

    // data struct to pass when creating a renderer
    struct RendererDescriptor {
        core::Window* window = nullptr; // top level window ptr (volt::core::Window)
        bool v_sync = true; // toggle v_sync
    };

    class Renderer
    {
        private:
            Renderer(const core::WindowState& windowState);

        public:

            ~Renderer();

            // Creates a Renderer object with a RendererDescriptor and returns a unique_ptr to the object
            static std::unique_ptr<Renderer> create(const RendererDescriptor& desc);

            // renders the completed frame scene
            void renderFrame(uint32_t width, uint32_t height);
    };

}

