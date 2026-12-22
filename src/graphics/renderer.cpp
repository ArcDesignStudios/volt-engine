#include <algorithm>
#include <utility>

#include <bgfx/bgfx.h>
#include <glm/gtc/matrix_transform.hpp>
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
        m_mainCamera(desc.mainCamera),
        m_vsync(desc.v_sync),
        m_init(init)
    {
        m_commandList.reserve(CONFIG.RENDER_COMMAND_INIT_ALLOC_SIZE);

        // create sampler uniform and 1x1 white fallback texture
        m_texColorUniform = bgfx::createUniform("s_texColor", bgfx::UniformType::Sampler);

        uint32_t white = 0xFFFFFFFF;
        m_fallbackTexture = bgfx::createTexture2D(
            1,
            1,
            false,
            1,
            bgfx::TextureFormat::RGBA8,
            BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP,
            bgfx::copy(&white, sizeof(white))
        );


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

    void Renderer::renderFrame(uint16_t width, uint16_t height)
    { 
        this->syncWindowAspectRatio(width, height);
        this->setupViews(width, height);
        this->sortCommands();
        this->submitBatches();
        bgfx::frame();
    }

    void Renderer::syncWindowAspectRatio(uint16_t width, uint16_t height)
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
            }
        }
    }

    void Renderer::setupViews(uint16_t width, uint16_t height)
    {
        if (!m_mainCamera) {
            return;
        }

        constexpr auto kSceneView = static_cast<bgfx::ViewId>(RenderPass::Scene);
        constexpr auto kUIView    = static_cast<bgfx::ViewId>(RenderPass::UI);

        bool homogeneousDepth = bgfx::getCaps()->homogeneousDepth;

        // RenderPass::Scene (View 0)
        // ------
        bgfx::setViewRect(kSceneView, 0, 0, static_cast<uint16_t>(width), static_cast<uint16_t>(height));
        bgfx::setViewClear(kSceneView, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000FF, 1.0f, 0); // black clear color (solid)

        glm::mat4 sceneView = m_mainCamera->getViewMatrix();
        glm::mat4 sceneProj = m_mainCamera->getProjectionMatrix(homogeneousDepth);

        bgfx::setViewTransform(kSceneView, glm::value_ptr(sceneView), glm::value_ptr(sceneProj));   
        bgfx::touch(kSceneView); // ensure screen always clears

        // RenderPass::UI (View 1): 2D UI (top-left origin, sequential draw order, no clear)
        // ---------
        bgfx::setViewRect(kUIView, 0, 0, static_cast<uint16_t>(width), static_cast<uint16_t>(height));
        bgfx::setViewMode(kUIView, bgfx::ViewMode::Sequential);
                
        glm::mat4 uiView(1.0f);
        glm::mat4 uiProj = homogeneousDepth
            ? glm::orthoLH_NO(0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, -1.0f, 1.0f)
            : glm::orthoLH_ZO(0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, -1.0f, 1.0f);

        bgfx::setViewTransform(kUIView, glm::value_ptr(uiView), glm::value_ptr(uiProj));
    }

    void Renderer::sortCommands()
    {
        // sort commands by pass then sortKey (stable_sort preserves UI submission order on equal keys)
        std::stable_sort(m_commandList.begin(), m_commandList.end(), 
            [](const RenderCommand& a, const RenderCommand& b) {
                if (a.pass != b.pass) {
                    return a.pass < b.pass;
                }
                return a.sortKey < b.sortKey;
            }
        );
    }

    void Renderer::submitBatches()
    {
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

            uint64_t bgfxState = pipeline ? pipeline->getState() : BGFX_STATE_DEFAULT;
            const auto viewId = static_cast<bgfx::ViewId>(headCmd.pass);

            // indexed slice commands (e.g. UI batches) are drawn individually without instancing
            if (headCmd.numIndices > 0) {

                bgfx::setTransform(glm::value_ptr(headCmd.transform));

                this->bindMesh(mesh, headCmd.startIndex, headCmd.numIndices);
                this->bindTexture(headCmd.texture);
                bgfx::setState(bgfxState);

                bgfx::submit(viewId, shader->getHandle());

                i++;
                continue;
            }

            // find range [i, j] of back to back commands sharing same pass and sortKey (same state)
            size_t j = i + 1;
            while (j < commandCount
                && m_commandList[j].pass == headCmd.pass
                && m_commandList[j].sortKey == headCmd.sortKey
                && m_commandList[j].texture == headCmd.texture
                && m_commandList[j].numIndices == 0) {
                j++;
            }

            if (headCmd.pass == RenderPass::Scene) {
                this->submitInstanced(i, j, mesh, shader, bgfxState, viewId);
            } else {
                this->submitSingle(headCmd, mesh, shader, bgfxState, viewId);
            }

            i = j;
        }
    }

    void Renderer::submitSingle(
        const RenderCommand& cmd,
        const Mesh* mesh,
        const Shader* shader,
        uint64_t bgfxState,
        bgfx::ViewId ViewId
    )
    {
        bgfx::setTransform(glm::value_ptr(cmd.transform));

        this->bindMesh(mesh, cmd.startIndex, cmd.numIndices);
        this->bindTexture(cmd.texture);

        bgfx::setState(bgfxState);
        bgfx::submit(ViewId, shader->getHandle());
    }

    void Renderer::submitInstanced(
        size_t start,
        size_t end,
        const Mesh* mesh,
        const Shader* shader,
        uint64_t bgfxState,
        bgfx::ViewId viewId
    )
    {
        uint32_t numInstances = static_cast<uint32_t>(end - start);
        const uint16_t stride = sizeof(glm::mat4);

        // check transient instance buffer capacity
        if (bgfx::getAvailInstanceDataBuffer(numInstances, stride) >= numInstances) {
            bgfx::InstanceDataBuffer idb;
            bgfx::allocInstanceDataBuffer(&idb, numInstances, stride);

            // cast buffer memory ptr to mt4 array ptr
            auto* instanceTransforms = reinterpret_cast<glm::mat4*>(idb.data);
            for (size_t k = 0; k < numInstances; ++k) {
                // assign matrix for index k
                instanceTransforms[k] = m_commandList[start + k].transform;
            }

            bgfx::setInstanceDataBuffer(&idb);

            this->bindMesh(mesh, 0, 0);
            this->bindTexture(m_commandList[start].texture);

            bgfx::setState(bgfxState);
            bgfx::submit(viewId, shader->getHandle());

        } else {
            // fallback if buffer is full, render one by one
            for (size_t k = start; k < end; ++k) {
                this->submitSingle(
                    m_commandList[k],
                    mesh,
                    shader,
                    bgfxState,
                    viewId
                );
            } 
        }   
    }


    void Renderer::bindMesh(const Mesh* mesh, uint32_t startIndex, uint32_t numIndices)
    {
        uint32_t count = (numIndices > 0) ? numIndices : UINT32_MAX;

        if (mesh->m_type == MeshType::Dynamic) {

            bgfx::setVertexBuffer(0, mesh->m_dvbh);
            bgfx::setIndexBuffer(mesh->m_dibh, startIndex, count);

        } else {
            bgfx::setVertexBuffer(0, mesh->m_vbh);
            bgfx::setIndexBuffer(mesh->m_ibh, startIndex, count);
        }
    }

    void Renderer::bindTexture(TextureResourceHandle handle)
    {
        Texture* tex = m_resourceManager->get(handle);

        // get the underlying handle, otherwise use the fallback
        bgfx::TextureHandle targetHandle = (tex && tex->isValid()) ? tex->m_handle : m_fallbackTexture;

        if (bgfx::isValid(m_texColorUniform) && bgfx::isValid(targetHandle)) {
            bgfx::setTexture(0, m_texColorUniform, targetHandle);
        }
    }

    Renderer::~Renderer()
    {
        // destroy color uniform and fallback texture

        if (bgfx::isValid(m_texColorUniform)) {
            bgfx::destroy(m_texColorUniform);
            m_texColorUniform = BGFX_INVALID_HANDLE;
        }

        if (bgfx::isValid(m_fallbackTexture)) {
            bgfx::destroy(m_fallbackTexture);
            m_fallbackTexture = BGFX_INVALID_HANDLE;
        }

        // log destruction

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

    void Renderer::endFrame() 
    {
        m_recordEnabled = false;

        auto& state = m_window->getWindowState();
        this->renderFrame(state.width, state.height);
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
}
