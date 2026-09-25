#include <utility>

#include <bgfx/bgfx.h>

#include "volt/graphics/renderer.hpp"
#include "volt/core/log.hpp"
#include "volt/core/window.hpp"

namespace volt::graphics {

    Renderer::Renderer(const RendererDescriptor& desc)
        : m_window(desc.window), m_resourceManager(desc.resourceManager)
    {
        auto& windowState = desc.window->getWindowState();
        core::Logger::log(
            core::LogType::Info,
            false,
            "Created renderer for window `{}` with dimensions {}x{}",
            windowState.title,
            windowState.width,
            windowState.height
        );
    }

    Renderer::~Renderer()
    {
        auto& windowState = m_window->getWindowState();
        core::Logger::log(
            core::LogType::Info,
            false,
            "Destroyed renderer for window `{}`",
            windowState.title        
        );

        m_resourceManager->shutdown();

        bgfx::shutdown();
    }

    // note: auto destroyes resource manager on shutdown
    std::unique_ptr<Renderer> Renderer::create(const RendererDescriptor &desc)
    {
        // check for vaild window (volt::core::Window)
        if (!desc.window) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Failed to create Renderer - window was invaild!"
            );
            return nullptr;
        }

        // check for vaild resource manager
        if (!desc.resourceManager) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Failed to create Renderer - resource manaager was invaild!"
            );
            return nullptr;
        }

        // check for vaild native window
        void* native_window = desc.window->getNativeHandle();
        if (!native_window) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Failed to create Renderer - native window handle was invaild!"
            );
            return nullptr;
        }

        // get window state
        core::WindowState window_state = desc.window->getWindowState();

        // create bgfx init structure
        bgfx::Init init;

        // set backend renderer (auto)
        init.type = bgfx::RendererType::Count;
        init.vendorId = BGFX_PCI_ID_NONE;

        // set resolution and refresh settings
        init.swapChain.width = window_state.width;
        init.swapChain.height = window_state.height;
        init.swapChain.nwh = native_window;
        init.reset = desc.v_sync ? BGFX_RESET_VSYNC : BGFX_RESET_NONE;

        if (!bgfx::init(init)) {
            // bgfx failed init
            
            core::Logger::log(
                core::LogType::Error,
                true,
                "Failed to create renderer - BGFX failed to initalize!"
            );

            return nullptr;
        }

        // Ensure vertex layout is initialized before building vertex buffers
        Vertex::init();

        auto renderer = std::unique_ptr<Renderer>(new Renderer(desc));
        return renderer;
    }

    void Renderer::beginFrame() 
    {
        // clear stale commands
        m_commandList.clear();

        // enable recording
        m_recordEnabled = true;
    };

    void Renderer::submitCommandBuffer(CommandBuffer& buffer)
    {
        // check if we are allowed to record
        if (!m_recordEnabled) {
            return; // skip command submission
        }

        for (auto& cmd : buffer.exportCommands())
        {            
            // note: dont check if it is valid here bc commandbuffer has already done that

            // move ownership to the renderer
            m_commandList.push_back(std::move(cmd));
        }
    }

    void Renderer::endFrame() 
    {
        m_recordEnabled = false;

        auto& state = m_window->getWindowState();
        this->renderFrame(state.width, state.height);
    };

    void Renderer::renderFrame(uint32_t width, uint32_t height)
    {
        bgfx::setViewRect(0, 0, 0, static_cast<uint16_t>(width), static_cast<uint16_t>(height));
        bgfx::setViewClear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000FF, 1.0f, 0); // black clear color (soild)
        bgfx::touch(0); // ensure screen always clears
        
        // submit each command recorded
        for (const auto& cmd : m_commandList) {
            // set transform
            bgfx::setTransform(&cmd.transform[0][0]);

            // get handles and bind them
            auto meshHandle = cmd.mesh;
            Mesh* mesh = m_resourceManager->get(meshHandle);
            if (!mesh) {
                return; // just skip
            }

            auto shaderHandle = cmd.shader;
            Shader* shader = m_resourceManager->get(shaderHandle);
            if (!shader) {
                return; // just skip
            }

            bgfx::setVertexBuffer(0, mesh->m_vbh);
            bgfx::setIndexBuffer(mesh->m_ibh);

            // Set state flags (e.g., write RGB + Alpha, Depth test enabled, Cull counter-clockwise)
            bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LESS);

            bgfx::submit(cmd.pass, shader->getHandle());
        }

        bgfx::frame();
    }

}
