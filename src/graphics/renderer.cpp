#include <bgfx/bgfx.h>
#include <bgfx/defines.h>
#include "volt/graphics/renderer.hpp"
#include "volt/core/log.hpp"
#include "volt/core/window.hpp"
#include "volt/graphics/resource_manager.hpp"

namespace volt::graphics {

    Renderer::Renderer(const RendererDescriptor& desc)
        : m_window(desc.window)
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

        // Ensure vertex layout is initialized before building vertex buffers
        Vertex::init();

        m_mesh = m_resourceManager.create<Mesh>(
            MeshDescriptor{
                .vertices = {
                    { -0.5f, -0.5f, 0.0f, 0x0000ffff }, // Bottom-Left: Red
                    {  0.5f, -0.5f, 0.0f, 0x00ff00ff }, // Bottom-Right: Green
                    {  0.5f,  0.5f, 0.0f, 0xff0000ff }, // Top-Right: Blue
                    { -0.5f,  0.5f, 0.0f, 0xffffffff }  // Top-Left: White
                },
                .indices = {
                    0, 1, 2, // First triangle (Bottom-Left -> Bottom-Right -> Top-Right)
                    0, 2, 3  // Second triangle (Bottom-Left -> Top-Right -> Top-Left)
                }
            }
        );

        if (!m_mesh.isValid()) {
            printf("invaild m");
            return;
        }

        m_shader = m_resourceManager.create<Shader>(
            ShaderDescriptor{
                .shaderName = "basic"
            }
        );

        if (!m_shader.isValid()) {
            printf("invaild m");
            return;
        }
    }

    Renderer::~Renderer()
    {
        auto& state = m_window->getWindowState();
        core::Logger::log(
            core::LogType::Info,
            false,
            "Destroyed renderer for window `{}`",
            state.title        
        );

        m_resourceManager.shutdown();
        bgfx::shutdown();
    }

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

        auto renderer = std::unique_ptr<Renderer>(new Renderer(desc));

        if (!renderer->m_mesh.isValid() || !renderer->m_shader.isValid()) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Failed to initialize Renderer test resources!"
            );
            return nullptr; // Prevents app from running with a broken renderer!
        }

        return renderer;
    }

    void Renderer::renderFrame(uint32_t width, uint32_t height)
    {
        bgfx::setViewRect(0, 0, 0, static_cast<uint16_t>(width), static_cast<uint16_t>(height));
        bgfx::setViewClear(
            0,
            BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH,
            0x303030ff,
            1.0f,
            0
        );

        // submit draw calls here
        auto* mesh = m_resourceManager.get(m_mesh);
        auto* shader = m_resourceManager.get(m_shader);

        if (mesh && shader && shader->isValid()) {
            bgfx::setVertexBuffer(0, mesh->m_vbh);
            bgfx::setIndexBuffer(mesh->m_ibh);
            bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_WRITE_Z);
            bgfx::submit(0, shader->getHandle());
        }

        bgfx::touch(0);
        bgfx::frame();
    }

}
