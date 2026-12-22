#pragma once

#include <glm/glm.hpp>

#include "volt/graphics/resource_manager.hpp"

namespace volt::graphics {

    // note: maps to bgfx render passes
    enum class RenderPass : uint16_t {
        Scene = 0,
        UI = 1
    };

    struct RenderCommand {

        private:

            friend class CommandBuffer;
            friend class Renderer;

            uint64_t sortKey = 0;

        public:

            MeshResourceHandle mesh;
            ShaderResourceHandle shader;
            TextureResourceHandle texture;
            PipelineResourceHandle pipeline;
            glm::mat4 transform;
            RenderPass pass;

            uint32_t startIndex = 0;
            uint32_t numIndices = 0;

            RenderCommand() = default;

            // allow moving & copying
            RenderCommand(const RenderCommand&) = default;
            RenderCommand& operator=(const RenderCommand&) = default;
            RenderCommand(RenderCommand&&) noexcept = default;
            RenderCommand& operator=(RenderCommand&&) noexcept = default;

            // helper method
            bool isValid() const
            {
                return (mesh.isValid() && shader.isValid());
            }
    };
}

