/**
 * @file renderer.hpp
 * @brief Definitions of structures and types used in renderer creation
 */


#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "render_command.hpp"
#include "resource_manager.hpp"
#include "command_buffer.hpp"

// forward declares

namespace volt::core {
    class Window;
    struct WindowState;
}

namespace volt::graphics {

    // data struct to pass when creating a renderer
    struct RendererDescriptor {
        core::Window* window = nullptr; // top level window ptr (volt::core::Window)
        ResourceManager* resourceManager = nullptr; // ptr to active volt::graphics::ResourceManager
        bool v_sync = true; // toggle v_sync
    };

    class Renderer
    {
        private:

            core::Window* m_window = nullptr; // window
            ResourceManager* m_resourceManager = nullptr; // resource manager
            bool m_recordEnabled = false; // command recording enabled
            
            std::vector<RenderCommand> m_commandList;

            Renderer(const RendererDescriptor& desc);

             // executes all stored commands
            void renderFrame(uint32_t width, uint32_t height);

        public:

            ~Renderer();

            // Creates a Renderer object with a RendererDescriptor and returns a unique_ptr to the object
            static std::unique_ptr<Renderer> create(const RendererDescriptor& desc);

            void beginFrame();
            // note: auto clears buffer and move commands
            void submitCommandBuffer(CommandBuffer& buffer);
            void endFrame(); 
    };

}

