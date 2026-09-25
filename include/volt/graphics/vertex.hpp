#pragma once

#include <bgfx/bgfx.h>
#include <cstdint>

namespace volt::graphics {

    struct Vertex {
        float x,y,z;
        uint32_t abgr; // packed argb color

        inline static bgfx::VertexLayout layout;

        static void init()
        {
            layout
                .begin()
                .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
                .add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Uint8, true) // normalized
                .end();
        }
    };

}
