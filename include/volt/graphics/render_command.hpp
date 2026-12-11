#pragma once

#include <glm/glm.hpp>

#include "volt/graphics/resource_manager.hpp"

namespace volt::graphics {

    struct RenderCommand {

        private:

            friend class CommandBuffer;
            friend class Renderer;

            uint64_t sortKey = 0;

        public:

            MeshResourceHandle mesh;
            ShaderResourceHandle shader;
            PipelineResourceHandle pipeline;
            glm::mat4 transform;
            uint16_t pass;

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
