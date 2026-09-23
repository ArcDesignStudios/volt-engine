#pragma once

#include <bgfx/bgfx.h>

#include "volt/graphics/vertex.hpp"

#include <cstdint>
#include <vector>

namespace volt::graphics {

    class ResourceManager;

    struct MeshDescriptor {
        std::vector<Vertex> vertices;
        std::vector<uint16_t> indices;
    };

    class Mesh {

        private:

            friend class ResourceManager;

            bgfx::VertexBufferHandle m_vbh;
            bgfx::IndexBufferHandle m_ibh;

            explicit Mesh(const MeshDescriptor& desc)
            {
                if (!desc.vertices.empty()) {
                    m_vbh = bgfx::createVertexBuffer(
                        bgfx::copy(desc.vertices.data(), static_cast<uint32_t>(desc.vertices.size() * sizeof(Vertex))),
                        Vertex::layout
                    );
                }

                if (!desc.indices.empty()) {
                    m_ibh = bgfx::createIndexBuffer(
                        bgfx::copy(desc.indices.data(), static_cast<uint32_t>(desc.indices.size() * sizeof(uint16_t)))
                    );
                }

            }

            void destroy()
            {
                if (bgfx::isValid(m_vbh)) {
                    bgfx::destroy(m_vbh);
                    m_vbh = BGFX_INVALID_HANDLE;
                }

                if (bgfx::isValid(m_ibh)) {
                    bgfx::destroy(m_ibh);
                    m_ibh = BGFX_INVALID_HANDLE;
                }
            }

            void bind(uint8_t stream = 0) const {
                if (bgfx::isValid(m_vbh)) {
                    bgfx::setVertexBuffer(stream, m_vbh);
                }

                if (bgfx::isValid(m_ibh)) {
                    bgfx::setIndexBuffer(m_ibh);
                }
            }
            
        public:

            ~Mesh();

            // prevent copying
            Mesh(const Mesh&) = delete;
            Mesh& operator=(const Mesh&) = delete;
            
            // allow moving
            Mesh(Mesh&& other) noexcept
                : m_vbh(other.m_vbh), m_ibh(other.m_ibh) {
                other.m_vbh = BGFX_INVALID_HANDLE;
                other.m_ibh = BGFX_INVALID_HANDLE;
            }

            Mesh& operator=(Mesh&& other) noexcept {
                if (this != &other) {
                    destroy();
                    m_vbh = other.m_vbh;
                    m_ibh = other.m_ibh;
                    other.m_vbh = BGFX_INVALID_HANDLE;
                    other.m_ibh = BGFX_INVALID_HANDLE;
                }
                return *this;
            }

    };
}
