#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "volt/graphics/command_buffer.hpp"
#include "volt/graphics/resource_manager.hpp"
#include "volt/graphics/vertex.hpp"
#include "volt/ui/ui_element.hpp"

namespace volt::ui {

    struct UIRendererDescriptor {
        graphics::ResourceManager* resourceManager = nullptr;
        graphics::ShaderResourceHandle defaultShader{};
        graphics::PipelineResourceHandle defaultPipeline{};
        float referenceHeight = 720.0f;
    };

    class UIRenderer {

        private:

            graphics::ResourceManager* m_resourceManager = nullptr;
            graphics::MeshResourceHandle m_mesh{};
            graphics::ShaderResourceHandle m_defaultShader{};
            graphics::PipelineResourceHandle m_defaultPipeline{};

            float m_referenceHeight = 720.0f;
            float m_uiScale = 1.0f;
            glm::vec2 m_viewportSize{1280.0f, 720.0f};

            std::vector<graphics::Vertex> m_vertices;
            std::vector<uint16_t> m_indices;

            // Cached batch info during traversal
            graphics::ShaderResourceHandle m_batchShader{};
            graphics::TextureResourceHandle m_batchTexture{};
            graphics::PipelineResourceHandle m_batchPipeline{};
            uint32_t m_batchStartIndex = 0;

            UIRenderer(
                graphics::ResourceManager* resourceManager,
                graphics::MeshResourceHandle mesh,
                graphics::ShaderResourceHandle defaultShader,
                graphics::PipelineResourceHandle defaultPipeline,
                float referenceHeight
            );

            void processNode(
                UIElement& element,
                const glm::vec2& parentAbsPos,
                const glm::vec2& parentScreenSize,
                graphics::CommandBuffer& buffer
            );

            void flushBatch(graphics::CommandBuffer& buffer);
            void appendQuad(const UIElement& element, uint32_t abgr);

            static uint32_t packColor(const glm::vec4& color);

        public:

            ~UIRenderer() = default;

            static std::unique_ptr<UIRenderer> create(const UIRendererDescriptor& desc);

            void beginFrame(const glm::vec2& viewportSize);
            void submit(UIElement& root, graphics::CommandBuffer& buffer);
            void endFrame();
            void update(UIElement& root, const glm::vec2& viewportSize, graphics::CommandBuffer& buffer);

            [[nodiscard]] glm::vec2 getVirtualViewportSize() const;
            [[nodiscard]] float getScale() const;

    };

}
