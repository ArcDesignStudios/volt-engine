#pragma once

#include "volt/ecs/ecs.hpp"
#include "volt/graphics/command_buffer.hpp"

namespace volt::ui {

    class UIRenderer {

        public:

            void update(
                volt::ecs::VoltECS* ecs,
                graphics::CommandBuffer buffer
            );

    };



}
