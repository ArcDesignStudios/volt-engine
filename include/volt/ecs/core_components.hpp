#pragma once

#include <glm/glm.hpp>
#include "volt/ecs/ecs.hpp"

namespace volt::ecs {

    struct ChildComponent {
        EntityHandle parent;
    };

    struct TransformComponent {
        glm::dvec3 position;
        glm::dvec3 rotation;
        glm::dvec3 scale;
        bool relativeToParent = true;
    }; 

}
