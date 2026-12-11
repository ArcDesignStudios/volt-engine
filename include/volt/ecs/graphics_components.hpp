#pragma once

#include "volt/graphics/resource_manager.hpp"

namespace volt::ecs {

    struct MeshComponent {
        volt::graphics::MeshResourceHandle mesh;
    };

    struct MaterialComponent {
        volt::graphics::ShaderResourceHandle shader;
        volt::graphics::PipelineResourceHandle pipeline;
    };

    struct CameraComponent {
        float fov = 60.0f;                                          
        float aspectRatio = 16.0f / 9.0f;                          
        float nearPlane = 0.1f;                                    
        float farPlane = 100.0f;
        bool isMainCamera = false;
    };

}
