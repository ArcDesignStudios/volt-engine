#pragma once

#include <bgfx/bgfx.h>

#include "volt/graphics/vertex.hpp"

#include <cstdint>
#include <vector>

namespace volt::graphics {

    class ResourceManager;

    enum class MeshType : uint8_t {
        Static = 0,
        Dynamic = 1
    };

    struct MeshDescriptor {
        std::vector<Vertex> vertices;
        std::vector<uint16_t> indices;
        MeshType type = MeshType::Static;
    };

    class Mesh {

        private:

            friend class ResourceManager;
            friend class Renderer;
            
            bgfx::VertexBufferHandle m_vbh = BGFX_INVALID_HANDLE;
            bgfx::IndexBufferHandle m_ibh = BGFX_INVALID_HANDLE;
            bgfx::DynamicVertexBufferHandle m_dvbh = BGFX_INVALID_HANDLE;
            bgfx::DynamicIndexBufferHandle m_dibh = BGFX_INVALID_HANDLE;

            MeshType m_type = MeshType::Static;

            explicit Mesh(const MeshDescriptor& desc)
                : m_type(desc.type)
            {

                switch(m_type) {

                    case MeshType::Static:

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

                        break;

                    case MeshType::Dynamic:

                        if (!desc.vertices.empty()) {
                            m_dvbh = bgfx::createDynamicVertexBuffer(
                                bgfx::copy(desc.vertices.data(), static_cast<uint32_t>(desc.vertices.size() * sizeof(Vertex))),
                                Vertex::layout,
                                BGFX_BUFFER_ALLOW_RESIZE
                            );
                        } else {
                            m_dvbh = bgfx::createDynamicVertexBuffer(64, Vertex::layout, BGFX_BUFFER_ALLOW_RESIZE);
                        }

                        if (!desc.indices.empty()) {
                            m_dibh = bgfx::createDynamicIndexBuffer(
                                bgfx::copy(desc.indices.data(), static_cast<uint32_t>(desc.indices.size() * sizeof(uint16_t))),
                                BGFX_BUFFER_ALLOW_RESIZE
                            );
                        } else {
                            m_dibh = bgfx::createDynamicIndexBuffer(64, BGFX_BUFFER_ALLOW_RESIZE);
                        }

                        break;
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

                if (bgfx::isValid(m_dvbh)) {
                    bgfx::destroy(m_dvbh);
                    m_dvbh = BGFX_INVALID_HANDLE;
                }

                if (bgfx::isValid(m_dibh)) {
                    bgfx::destroy(m_dibh);
                    m_dibh = BGFX_INVALID_HANDLE;
                }
            }
            
        public:

            ~Mesh() {
                destroy();
            }

            // prevent copying
            Mesh(const Mesh&) = delete;
            Mesh& operator=(const Mesh&) = delete;
            
            // allow moving
            Mesh(Mesh&& other) noexcept
                : m_vbh(other.m_vbh),
                  m_ibh(other.m_ibh),
                  m_dvbh(other.m_dvbh),
                  m_dibh(other.m_dibh),
                  m_type(other.m_type) {
                other.m_vbh = BGFX_INVALID_HANDLE;
                other.m_ibh = BGFX_INVALID_HANDLE;
                other.m_dvbh = BGFX_INVALID_HANDLE;
                other.m_dibh = BGFX_INVALID_HANDLE;
            }

            Mesh& operator=(Mesh&& other) noexcept {
                if (this != &other) {
                    destroy();
                    m_vbh = other.m_vbh;
                    m_ibh = other.m_ibh;
                    m_dvbh = other.m_dvbh;
                    m_dibh = other.m_dibh;
                    m_type = other.m_type;
                    other.m_vbh = BGFX_INVALID_HANDLE;
                    other.m_ibh = BGFX_INVALID_HANDLE;
                    other.m_dvbh = BGFX_INVALID_HANDLE;
                    other.m_dibh = BGFX_INVALID_HANDLE;
                }
                return *this;
            }

            void update(const std::vector<Vertex>& vertices, const std::vector<uint16_t>& indices) {
                if (m_type != MeshType::Dynamic) {
                    return;
                }

                if (!vertices.empty() && bgfx::isValid(m_dvbh)) {
                    bgfx::update(m_dvbh, 0, bgfx::copy(vertices.data(), static_cast<uint32_t>(vertices.size() * sizeof(Vertex))));
                }

                if (!indices.empty() && bgfx::isValid(m_dibh)) {
                    bgfx::update(m_dibh, 0, bgfx::copy(indices.data(), static_cast<uint32_t>(indices.size() * sizeof(uint16_t))));
                }
            }

    };
}
