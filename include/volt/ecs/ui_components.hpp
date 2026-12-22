#pragma once

#include <memory>
#include "volt/ui/ui_element.hpp"

namespace volt::ecs {

    /// Attaches a retained-mode UI hierarchy to an ECS entity.
    struct UICanvasComponent {

        std::shared_ptr<volt::ui::UIElement> root = []() {
            auto element = std::make_shared<volt::ui::UIElement>();
            // Init background to transparent as it's a canvas
            element->style.backgroundColor.a = 0.0f;
            return element;
        }();

        int sortOrder = 0;

    };

}
