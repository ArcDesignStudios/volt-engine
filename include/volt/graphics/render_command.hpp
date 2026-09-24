#pragma once

#include <glm.hpp>
#include "resource_manager.hpp"

namespace volt::graphics {

    struct RenderCommand {
        MeshResourceHandle mesh;
        glm::mat4 transform;
        ShaderResourceHandle shader;
        uint16_t pass;

        RenderCommand() = default;

        // disable copying but allow moving
        RenderCommand(const RenderCommand&) = delete;
        RenderCommand& operator=(const RenderCommand&) = delete;
        RenderCommand(RenderCommand&&) noexcept = default;
        RenderCommand& operator=(RenderCommand&&) noexcept = default;

        // helper method
        bool isVaild() const
        {
            return (mesh.isValid() && shader.isValid());
        }
    };
}
