#include "volt/ui/ui_renderer.hpp"

#include <algorithm>

#include "volt/core/log.hpp"

namespace volt::ui {

    UIRenderer::UIRenderer(
        graphics::ResourceManager* resourceManager,
        graphics::MeshResourceHandle mesh,
        graphics::ShaderResourceHandle defaultShader,
        graphics::PipelineResourceHandle defaultPipeline,
        float referenceHeight
    )
    :   m_resourceManager(resourceManager),
        m_mesh(mesh),
        m_defaultShader(defaultShader),
        m_defaultPipeline(defaultPipeline),
        m_referenceHeight(referenceHeight)
    {
        m_vertices.reserve(1024);
        m_indices.reserve(1536);
    }

    void UIRenderer::processNode(
        UIElement& element,
        const glm::vec2& parentAbsPos,
        const glm::vec2& parentScreenSize,
        graphics::CommandBuffer& buffer
    )
    {
        if (!element.visible) {
            return;
        }

        const float scale = element.scaleWithScreen ? m_uiScale : 1.0f;

        const glm::vec2 scaledSize = element.size * scale;
        const glm::vec2 scaledPos = element.position * scale;
        const glm::vec2 anchorFactor = element.anchor;

        // Anchor point on parent minus element pivot offset, plus scaled local offset
        element.computedSize = scaledSize;
        element.absolutePosition =
            parentAbsPos +
            (parentScreenSize * anchorFactor) +
            scaledPos -
            (scaledSize * anchorFactor);

        // Emit quad when alpha > 0 (transparent containers still lay out children)
        if (element.style.backgroundColor.a > 0.0f) {

            auto shader = element.style.shader.isValid() ? element.style.shader : m_defaultShader;
            auto pipeline = element.style.pipline.isValid() ? element.style.pipline : m_defaultPipeline;
            auto texture = element.style.texture;

            // Flush the current batch whenever shader, pipeline, or texture changes
            if (shader != m_batchShader || pipeline != m_batchPipeline || texture != m_batchTexture) {
                this->flushBatch(buffer);
                m_batchShader = shader;
                m_batchPipeline = pipeline;
                m_batchTexture = texture;
            }

            this->appendQuad(element, packColor(element.style.backgroundColor));
        }

        const auto& children = element.getChildren();
        if (children.empty()) {
            return;
        }

        // Sort lightweight ptrs by zIndex without mutating hierarchy order
        std::vector<UIElement*> sortedChildren;
        sortedChildren.reserve(children.size());

        for (const auto& child : children) {
            if (child) {
                sortedChildren.push_back(child.get());
            }
        }

        std::stable_sort(sortedChildren.begin(), sortedChildren.end(),
            [](const UIElement* a, const UIElement* b) {
                return a->zIndex < b->zIndex;
            }
        );

        for (UIElement* child : sortedChildren) {
            this->processNode(*child, element.absolutePosition, element.computedSize, buffer);
        }
    }

    void UIRenderer::flushBatch(graphics::CommandBuffer& buffer)
    {
        const uint32_t totalIndices = static_cast<uint32_t>(m_indices.size());
        const uint32_t numIndices = totalIndices - m_batchStartIndex;

        if (numIndices == 0) {
            return;
        }

        graphics::RenderCommand cmd{};
        cmd.pass = graphics::RenderPass::UI;
        cmd.mesh = m_mesh;
        cmd.shader = m_batchShader;
        cmd.pipeline = m_batchPipeline;
        cmd.texture = m_batchTexture;
        cmd.transform = glm::mat4(1.0f);
        cmd.startIndex = m_batchStartIndex;
        cmd.numIndices = numIndices;

        buffer.submitCommand(std::move(cmd));
        m_batchStartIndex = totalIndices;
    }

    void UIRenderer::appendQuad(const UIElement& element, uint32_t abgr)
    {
        // Bail out before exceeding 16-bit index limits
        if (m_vertices.size() + 4 > UINT16_MAX) {
            return;
        }

        const uint16_t baseVertex = static_cast<uint16_t>(m_vertices.size());

        const float x0 = element.absolutePosition.x;
        const float y0 = element.absolutePosition.y;
        const float x1 = x0 + element.computedSize.x;
        const float y1 = y0 + element.computedSize.y;

        // CW winding (TL -> TR -> BR -> BL); layout: { x, y, z, abgr, u, v }
        m_vertices.push_back({x0, y0, 0.0f, 0.0f, 0.0f, 1.0f, abgr, 0.0f, 0.0f});
        m_vertices.push_back({x1, y0, 0.0f, 0.0f, 0.0f, 1.0f, abgr, 1.0f, 0.0f});
        m_vertices.push_back({x1, y1, 0.0f, 0.0f, 0.0f, 1.0f, abgr, 1.0f, 1.0f});
        m_vertices.push_back({x0, y1, 0.0f, 0.0f, 0.0f, 1.0f, abgr, 0.0f, 1.0f}); 

        // Two triangles split along the TL-BR diagonal
        m_indices.push_back(baseVertex + 0);
        m_indices.push_back(baseVertex + 1);
        m_indices.push_back(baseVertex + 2);
        m_indices.push_back(baseVertex + 2);
        m_indices.push_back(baseVertex + 3);
        m_indices.push_back(baseVertex + 0);
    }

    uint32_t UIRenderer::packColor(const glm::vec4& color)
    {
        auto toByte = [](float c) -> uint32_t {
            float clamped = std::clamp(c, 0.0f, 1.0f);
            return static_cast<uint32_t>(clamped * 255.0f + 0.5f);
        };

        uint32_t r = toByte(color.r);
        uint32_t g = toByte(color.g);
        uint32_t b = toByte(color.b);
        uint32_t a = toByte(color.a);

        // Pack into 0xAABBGGRR
        return (a << 24) | (b << 16) | (g << 8) | r;
    }

    std::unique_ptr<UIRenderer> UIRenderer::create(const UIRendererDescriptor& desc)
    {
        if (!desc.resourceManager) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Failed to create UIRenderer - invalid ResourceManager!"
            );
            return nullptr;
        }

        if (!desc.defaultShader.isValid()) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Failed to create UIRenderer - invalid default shader!"
            );
            return nullptr;
        }

        graphics::MeshDescriptor meshDesc;
        meshDesc.type = graphics::MeshType::Dynamic;

        auto meshHandle = desc.resourceManager->create<graphics::Mesh>(meshDesc);
        if (!meshHandle.isValid()) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Failed to create UIRenderer - failed to create dynamic mesh!"
            );
            return nullptr;
        }

        return std::unique_ptr<UIRenderer>(new UIRenderer(
            desc.resourceManager,
            meshHandle,
            desc.defaultShader,
            desc.defaultPipeline,
            desc.referenceHeight
        ));
    }

    void UIRenderer::beginFrame(const glm::vec2& viewportSize)
    {
        m_viewportSize = viewportSize;

        if (m_referenceHeight > 0.0f && viewportSize.y > 0.0f) {
            m_uiScale = viewportSize.y / m_referenceHeight;
        } else {
            m_uiScale = 1.0f;
        }

        m_vertices.clear();
        m_indices.clear();

        m_batchShader = m_defaultShader;
        m_batchPipeline = m_defaultPipeline;
        m_batchTexture = graphics::VOLT_INVALID_RESOURCE_HANDLE<graphics::Texture>;
        m_batchStartIndex = 0;
    }

    void UIRenderer::submit(UIElement& root, graphics::CommandBuffer& buffer)
    {
        this->processNode(root, glm::vec2(0.0f, 0.0f), m_viewportSize, buffer);
        this->flushBatch(buffer);
    }

    void UIRenderer::endFrame()
    {
        if (!m_vertices.empty()) {
            if (auto* mesh = m_resourceManager->get(m_mesh)) {
                mesh->update(m_vertices, m_indices);
            }
        }
    }

    void UIRenderer::update(UIElement& root, const glm::vec2& viewportSize, graphics::CommandBuffer& buffer)
    {
        this->beginFrame(viewportSize);
        this->submit(root, buffer);
        this->endFrame();
    }

    glm::vec2 UIRenderer::getVirtualViewportSize() const
    {
        return m_viewportSize / m_uiScale;
    }

    float UIRenderer::getScale() const
    {
        return m_uiScale;
    }

}
