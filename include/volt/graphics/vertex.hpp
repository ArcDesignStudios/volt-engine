#pragma once

#include <bgfx/bgfx.h>
#include <cstdint>

namespace volt::graphics {

    struct Vertex {
        float x,y,z;
        float nx, ny, nz;
        uint32_t abgr; //packed 0xAABBGGRR (little-endian RGBA bytes) 
        float u, v;

        inline static bgfx::VertexLayout layout;

        static void init()
        {
            layout
                .begin()
                .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
                .add(bgfx::Attrib::Normal,  3, bgfx::AttribType::Float)
                .add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Uint8, true) // normalized
                .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
                .end();
        }
    };

}
