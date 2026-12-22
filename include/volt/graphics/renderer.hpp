/**
 * @file renderer.hpp
 * @brief Definitions of structures and types used in renderer creation
 */


#pragma once

#include <cstdint>
#include <memory>
#include <vector>
#include <mutex>

#include "volt/graphics/render_command.hpp"
#include "volt/graphics/resource_manager.hpp"
#include "volt/graphics/command_buffer.hpp"
#include "volt/graphics/camera.hpp"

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
        Camera* mainCamera;
    };

    class Renderer
    {
        private:

            std::mutex m_collectMutex;

            core::Window* m_window = nullptr; // window
            ResourceManager* m_resourceManager = nullptr; // resource manager 
            std::vector<RenderCommand> m_commandList;
            Camera* m_mainCamera = nullptr;

            bool m_recordEnabled = false; // command recording enabled
            bool m_vsync;

            uint16_t m_width; // cached window size
            uint16_t m_height; // cached window size

            // texture sampler uniform and 1x1 white fallback for untextured draw calls
            bgfx::UniformHandle m_texColorUniform = BGFX_INVALID_HANDLE;
            bgfx::TextureHandle m_fallbackTexture = BGFX_INVALID_HANDLE;

            bgfx::Init m_init;
            
            Renderer(const RendererDescriptor& desc, bgfx::Init& init);

            void renderFrame(uint16_t width, uint16_t height);

            void syncWindowAspectRatio(uint16_t width, uint16_t height);
            void setupViews(uint16_t width, uint16_t height);
            
            void sortCommands();
            void submitBatches();

            void submitSingle(
                const RenderCommand& cmd,
                const Mesh* mesh,
                const Shader* shader,
                uint64_t bgfxState,
                bgfx::ViewId ViewId
            );

            void submitInstanced(
                size_t start,
                size_t end,
                const Mesh* mesh,
                const Shader* shader,
                uint64_t bgfxState,
                bgfx::ViewId viewId
            );

            void bindMesh(const Mesh* mesh, uint32_t startIndex, uint32_t numIndices);
            void bindTexture(TextureResourceHandle handle); 

        public:

            ~Renderer();

            // Creates a Renderer object with a RendererDescriptor and returns a unique_ptr to the object
            static std::unique_ptr<Renderer> create(const RendererDescriptor& desc);

            void beginFrame();
            void endFrame(); 

            // note: auto clears buffer and move commands
            void submitCommandBuffer(CommandBuffer& buffer);
            void setMainCamera(Camera* camera);
    };

}

