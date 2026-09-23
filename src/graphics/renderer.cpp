#include <bgfx/bgfx.h>
#include <bgfx/defines.h>
#include "volt/graphics/renderer.hpp"
#include "volt/core/log.hpp"
#include "volt/core/window.hpp"

namespace volt::graphics {

    Renderer::Renderer(const core::WindowState& windowState)
    {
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

        return std::unique_ptr<Renderer>(new Renderer(window_state));
    }

    void Renderer::renderFrame(uint32_t width, uint32_t height)
    {
        bgfx::setViewRect(0, 0, 0, static_cast<uint16_t>(width), static_cast<uint16_t>(height));
        bgfx::setViewClear(
            0,
            BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH,
            0xff0000ff,
            1.0f,
            0
        );

        // submit draw calls here
        bgfx::touch(0);
        bgfx::frame();
    }

}
