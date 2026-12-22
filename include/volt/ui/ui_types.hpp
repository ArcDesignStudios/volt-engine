#pragma once

#include <glm/glm.hpp>

#include "volt/graphics/resource_manager.hpp"

namespace volt::ui {

    enum class UIAnchor {
        TopLeft,
        TopCenter,
        TopRight,
        CenterLeft,
        Center,
        CenterRight,
        BottomLeft,
        BottomCenter,
        BottomRight
    };

    // Base level config for UI elements
    struct UIStyle {
        glm::vec4 backgroundColor {1.0f, 1.0f, 1.0f, 1.0f}; // default to white
        glm::vec4 borderColor {0.0f, 0.0f, 0.0f, 1.0f}; // default to black
        float borderWidth {1.0f};
        float cornerRadius {4.0f};

        // optional overrides
        graphics::ShaderResourceHandle shader{};
        graphics::TextureResourceHandle texture{};
        graphics::PipelineResourceHandle pipline{};
    };

}
