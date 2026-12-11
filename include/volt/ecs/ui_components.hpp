#pragma once

#include <glm/glm.hpp>

namespace volt::ecs {

    // Everything a UI entity needs by default
    struct UIComponent {
        glm::vec2 position {0.0f, 0.0f};
        glm::vec2 absolutePosition {0.0f, 0.0f};
        glm::vec2 size {50.0f, 50.0f};
        bool visible = true;
        int zIndex {0};
    };

    // Base Componenet for visible UI element components (e.g., buttons, text)
    struct UIFrameComponent {
        glm::vec4 backgroundColor {1.0f, 1.0f, 1.0f, 1.0f}; // default to white
        glm::vec4 borderColor {0.0f, 0.0f, 0.0f, 1.0f}; // default to black
        float borderWidth {1.0f};
        float cornerRadius {4.0f};
    };

}


