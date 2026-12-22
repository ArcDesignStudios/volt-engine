#pragma once

#include <cstddef>
#include <cstdint>

#include "volt/graphics/mesh.hpp"

namespace volt::graphics {

    // Reads raw .glb file bytes into a MeshDescriptor
    // Returns false on invalid data or if vertex count exceeds bounds
    bool loadGLB(const uint8_t* data, size_t size, MeshDescriptor& out);

}
