#include <utility>

#include <bgfx/bgfx.h>
#include <glm/gtc/type_ptr.hpp>

#include "volt/graphics/renderer.hpp"
#include "bgfx/defines.h"
#include "volt/core/log.hpp"
#include "volt/core/window.hpp"
#include "volt/volt_config.hpp"

namespace volt::graphics {

    Renderer::Renderer(const RendererDescriptor& desc, bgfx::Init& init)
        : m_window(desc.window),
        m_resourceManager(desc.resourceManager), 
        m_cameras(desc.cameras),
        m_vsync(desc.v_sync),
        m_init(init)
    {
        m_commandList.reserve(CONFIG.RENDER_COMMAND_INIT_ALLOC_SIZE);

        auto& windowState = desc.window->getWindowState();

        m_width = windowState.width;
        m_height = windowState.height;

        core::Logger::log(
            core::LogType::Info,
            false,
            "Created renderer for window `{}` with dimensions {}x{}",
            windowState.title,
            windowState.width,
            windowState.height
        );

        // set up camera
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

        auto renderer = std::unique_ptr<Renderer>(new Renderer(desc, init));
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
        if (!m_recordEnabled || buffer.empty()) {
            return; // skip command submission
        }

        std::lock_guard<std::mutex> lock(m_collectMutex);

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
        // re-initalize swapchain if window size changes
        if (width != m_width || height != m_height) {
            if (width > 0 && height > 0) {
                m_width = width;
                m_height = height;

                m_init.swapChain.width = m_width;
                m_init.swapChain.height = m_height;

                uint32_t resetFlags = m_vsync ? BGFX_RESET_VSYNC : BGFX_RESET_NONE;
                bgfx::reset(resetFlags, &m_init.swapChain);
                printf("screen reset");
            }
        }

        bgfx::setViewRect(0, 0, 0, static_cast<uint16_t>(width), static_cast<uint16_t>(height));
        bgfx::setViewClear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000FF, 1.0f, 0); // black clear color (solid)
        this->setCameraFrameSettings();
        bgfx::touch(0); // ensure screen always clears

        // sort commands by key
        std::sort(m_commandList.begin(), m_commandList.end(), 
            [](const RenderCommand& a, const RenderCommand& b) {
                return a.sortKey < b.sortKey;
            }
        );
        
        // batch and submit each command
        size_t i = 0;
        const size_t commandCount = m_commandList.size();

        while (i < commandCount) {
            const auto& headCmd = m_commandList[i];

            // copy handles bc m_resourceManager->get() must use a mutable refrence
            auto meshHandle = headCmd.mesh;
            auto shaderHandle = headCmd.shader;
            auto pipelineHandle = headCmd.pipeline;

            // validate resources for the batch head
            Mesh* mesh = m_resourceManager->get(meshHandle);
            Shader* shader = m_resourceManager->get(shaderHandle);
            Pipeline* pipeline = m_resourceManager->get(pipelineHandle);

            if (!mesh || !shader) {
                i++;
                continue;
            }

            // find range [i, j] of back to back commands sharing same sortKey (same state)
            size_t j = i + 1;
            while (j < commandCount && m_commandList[j].sortKey == headCmd.sortKey) {
                j++;
            }

            uint32_t numInstances = static_cast<uint32_t>(j - i);

            // if there is more than 1 of an identical object, instance it 
            if (numInstances > 1) {
                const uint16_t stride = sizeof(glm::mat4);

                // check transient instance buffer capacity
                if (bgfx::getAvailInstanceDataBuffer(numInstances, stride) >= numInstances) {
                    bgfx::InstanceDataBuffer idb;
                    bgfx::allocInstanceDataBuffer(&idb, numInstances, stride);

                    // cast buffer memory ptr to mt4 array ptr
                    auto* instanceTransforms = reinterpret_cast<glm::mat4*>(idb.data);
                    for (size_t k = 0; k < numInstances; ++k) {
                        // assign matrix for index k
                        instanceTransforms[k] = m_commandList[i + k].transform;
                    }

                    bgfx::setInstanceDataBuffer(&idb);
                } else {
                    // fallback if buffer is full, render one by one
                    for (size_t k = i; k < j; ++k) {
                        bgfx::setTransform(glm::value_ptr(m_commandList[k].transform));
                        bgfx::setVertexBuffer(0, mesh->m_vbh);
                        bgfx::setIndexBuffer(mesh->m_ibh);
                        uint64_t bgfxState = pipeline ? pipeline->getState() : BGFX_STATE_DEFAULT;
                        bgfx::setState(bgfxState);
                        bgfx::submit(headCmd.pass, shader->getHandle());
                    } 
                }
            } else {
                bgfx::setTransform(glm::value_ptr(headCmd.transform));
            }

            // bind vertex & index buffers
            bgfx::setVertexBuffer(0, mesh->m_vbh);
            bgfx::setIndexBuffer(mesh->m_ibh);

            // bind pipeline state
            uint64_t bgfxState = pipeline ? pipeline->getState() : BGFX_STATE_DEFAULT;
            bgfx::setState(bgfxState);

            bgfx::submit(headCmd.pass, shader->getHandle());

            // go to next batch
            i = j;
        }

        bgfx::frame();
    }

    void Renderer::setCameraFrameSettings()
    {
        bool homogeneousDepth = bgfx::getCaps()->homogeneousDepth;

        for (Camera* c : m_cameras) {
            if (!c) {
                continue;
            }

            glm::mat4 view = c->getViewMatrix();
            glm::mat4 proj = c->getProjectionMatrix(homogeneousDepth);

            bgfx::setViewTransform(c->getViewID(), glm::value_ptr(view), glm::value_ptr(proj));

        }
    }

}
