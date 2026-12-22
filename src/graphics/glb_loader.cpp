#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

#include "volt/graphics/glb_loader.hpp"

#include <cmath>
#include <cstdint>
#include <limits>

namespace volt::graphics {

    static void appendMesh(
        const cgltf_mesh* mesh,
        const cgltf_float m[16],
        MeshDescriptor& out,
        bool& overflow
    ) {

        for (cgltf_size p = 0; p < mesh->primitives_count; ++p) {
            const cgltf_primitive& prim = mesh->primitives[p];
            if (prim.type != cgltf_primitive_type_triangles) {
                continue;
            }

            const cgltf_accessor* pos_acc = nullptr;
            const cgltf_accessor* norm_acc = nullptr;
            const cgltf_accessor* uv_acc = nullptr;
            const cgltf_accessor* col_acc = nullptr;

            for (cgltf_size a = 0; a < prim.attributes_count; ++a) {
                const cgltf_attribute& attr = prim.attributes[a];
                if (attr.type == cgltf_attribute_type_position) {
                    pos_acc = attr.data;
                } 
                else if (attr.type == cgltf_attribute_type_normal) {
                    norm_acc = attr.data;
                }
                else if (attr.type == cgltf_attribute_type_texcoord &&
                    attr.index == 0)
                {
                    uv_acc = attr.data;
                }
                else if (attr.type == cgltf_attribute_type_color && 
                    attr.index == 0) 
                {
                    col_acc = attr.data;
                }
            }

            if (!pos_acc) {
                continue;
            }

            const size_t vcount = pos_acc->count;
            const size_t max_verts = static_cast<size_t>(std::numeric_limits<uint16_t>::max()) + 1;
            if (out.vertices.size() + vcount > max_verts) {
                overflow = true;
                return;
            }

            const uint32_t base_vertex = static_cast<uint32_t>(out.vertices.size());
            out.vertices.resize(base_vertex + vcount);

            for (size_t i = 0; i < vcount; ++i) {
                float pos[3] = {0.0f, 0.0f, 0.0f};
                cgltf_accessor_read_float(pos_acc, i, pos, 3);

                // apply world transform
                float tx = m[0] * pos[0] + m[4] * pos[1] + m[8]  * pos[2] + m[12];
                float ty = m[1] * pos[0] + m[5] * pos[1] + m[9]  * pos[2] + m[13];
                float tz = m[2] * pos[0] + m[6] * pos[1] + m[10] * pos[2] + m[14];

                Vertex& v = out.vertices[base_vertex + i];
                v.x = tx;
                v.y = ty;
                v.z = tz;

                if (norm_acc) {
                    float n[3] = {0.0f, 0.0f, 0.0f};
                    cgltf_accessor_read_float(norm_acc, i, n, 3);

                    float nx = m[0] * n[0] + m[4] * n[1] + m[8]  * n[2];
                    float ny = m[1] * n[0] + m[5] * n[1] + m[9]  * n[2];
                    float nz = m[2] * n[0] + m[6] * n[1] + m[10] * n[2];
                    float len = std::sqrt(nx * nx + ny * ny + nz * nz);
                    if (len > 0.0f) {
                        nx /= len;
                        ny /= len;
                        nz /= len;
                    } else {
                        nx = 0.0f;
                        ny = 1.0f;
                        nz = 0.0f;
                    }

                    v.nx = nx;
                    v.ny = ny;
                    v.nz = nz;
                } else {
                    v.nx = 0.0f;
                    v.ny = 1.0f;
                    v.nz = 0.0f;
                } 

                if (uv_acc) {
                    float uv[2] = {0.0f, 0.0f};
                    cgltf_accessor_read_float(uv_acc, i, uv, 2);
                    v.u = uv[0];
                    v.v = uv[1];
                }

                if (col_acc) {
                    float col[4] = {1.0f, 1.0f, 1.0f, 1.0f};
                    cgltf_accessor_read_float(col_acc, i, col, 4);
                    auto toByte = [](float c) -> uint32_t {
                        if (c < 0.0f) return 0u;
                        if (c > 1.0f) return 255u;
                        return static_cast<uint32_t>(c * 255.0f + 0.5f);
                    };
                    v.abgr = toByte(col[0])
                           | (toByte(col[1]) << 8)
                           | (toByte(col[2]) << 16)
                           | (toByte(col[3]) << 24);
                } else {
                    v.abgr = 0xffffffff; // opaque white (otherwise resize() leaves it at 0)
                }
            }

            if (prim.indices) {
                const size_t icount = prim.indices->count;
                out.indices.reserve(out.indices.size() + icount);
                for (size_t i = 0; i < icount; ++i) {
                    cgltf_size idx = cgltf_accessor_read_index(prim.indices, i);
                    out.indices.push_back(static_cast<uint16_t>(base_vertex + idx));
                }
            } else {
                out.indices.reserve(out.indices.size() + vcount);
                for (size_t i = 0; i < vcount; ++i) {
                    out.indices.push_back(static_cast<uint16_t>(base_vertex + i));
                }
            }
        }
    }

    bool loadGLB(const uint8_t *data, size_t size, MeshDescriptor &out) {
        if (!data || size == 0) {
            return false;
        }

        cgltf_options options = {};
        cgltf_data* gltf = nullptr;

        if (cgltf_parse(&options, data, size, &gltf) != cgltf_result_success) {
            return false;
        }

        if (cgltf_load_buffers(&options, gltf, nullptr) != cgltf_result_success) {
            cgltf_free(gltf);
            return false;
        }

        out.vertices.clear();
        out.indices.clear();
    
        bool overflow = false;

        if (gltf->nodes_count > 0) {
            for (cgltf_size i = 0; i < gltf->nodes_count; ++i) {
                const cgltf_node* node = &gltf->nodes[i];
                if (!node->mesh) {
                    continue;
                }

                cgltf_float world[16];
                cgltf_node_transform_world(node, world);

                appendMesh(node->mesh, world, out, overflow);
                if (overflow) {
                    break;
                }
            }
        } else {
            const cgltf_float identity[16] = {
                1, 0, 0, 0,
                0, 1, 0, 0,
                0, 0, 1, 0,
                0, 0, 0, 1
            };

            for (cgltf_size i = 0; i < gltf->meshes_count; ++i) {
                appendMesh(&gltf->meshes[i], identity, out, overflow);
                if (overflow) {
                    break;
                }
            }
        }

        cgltf_free(gltf);
        if (overflow || out.vertices.empty()) {
            out.vertices.clear();
            out.indices.clear();
            return false;
        }
        return true;
    }
}
