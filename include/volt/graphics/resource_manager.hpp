#pragma once

#include <cstdint>
#include <memory>
#include <tuple>
#include <vector>

#include "volt/core/log.hpp"

#include "volt/graphics/font.hpp"
#include "volt/graphics/mesh.hpp"
#include "volt/graphics/shader.hpp"
#include "volt/graphics/texture.hpp"
#include "volt/graphics/pipeline.hpp"

namespace volt::graphics {

    template<typename T>
    struct ResourcePool {

        struct ResourceSlot {
            std::unique_ptr<T> resource{nullptr}; // pointer to object
            uint32_t generation{0};  // gen of slot
            bool alive{false};    // slot occupancy state
        };
                         
        std::vector<ResourceSlot> slots;  // storage
        std::vector<uint32_t> freeIndices;   // recycled slot IDs ready for reuse
    };

    template<typename T>
    struct ResourceHandle
    {
        uint32_t id;
        uint32_t gen;

        // vaild check helper
        [[nodiscard]] bool isValid() const {
            return id != 0 || gen != 0; 
        }

        // operator definitions
        bool operator==(const ResourceHandle& other) const {
            return id == other.id && gen == other.gen;
        }
        bool operator!=(const ResourceHandle& other) const {
            return !(*this == other);
        }
    };

    template<typename T>
    inline constexpr ResourceHandle<T> VOLT_INVALID_RESOURCE_HANDLE {0,0};

    using FontResourceHandle = ResourceHandle<Font>;
    using MeshResourceHandle = ResourceHandle<Mesh>;
    using ShaderResourceHandle = ResourceHandle<Shader>;
    using TextureResourceHandle = ResourceHandle<Texture>;
    using PipelineResourceHandle = ResourceHandle<Pipeline>;

    class ResourceManager
    {
        private:

            std::tuple<
                ResourcePool<Font>,
                ResourcePool<Mesh>,
                ResourcePool<Shader>,
                ResourcePool<Texture>,
                ResourcePool<Pipeline>
            > m_resourcePools;

            template<typename T>
            ResourcePool<T>& getPool() {
                return std::get<ResourcePool<T>>(m_resourcePools);
            }

        public:

            ResourceManager() = default;
            ~ResourceManager() = default;

            // Creates a resource with a resource type and its corrosponding descriptor
            template<typename ResourceType, typename DescriptorType>
            ResourceHandle<ResourceType> create(const DescriptorType& desc)
            {
                auto& pool = getPool<ResourceType>();
                uint32_t index = 0;

                // check for free slots
                if (!pool.freeIndices.empty()) {
                    index = pool.freeIndices.back();
                    pool.freeIndices.pop_back();
                }
                else {
                    // allocate a new slot at the end
                    index = static_cast<uint32_t>(pool.slots.size());
                    pool.slots.emplace_back();
                    pool.slots[index].generation = 1; // start at gen 1 so gen=0 remains reserved
                }

                auto& slot = pool.slots[index];
                slot.resource = std::unique_ptr<ResourceType>(new ResourceType(desc));
                slot.alive = true;

                return ResourceHandle<ResourceType>{ index, slot.generation };
            }

            // Destroys a resource with a given type and handle
            // NOTE: sets the handle to invaild if found to be stale
            template<typename ResourceType>
            void destroy(ResourceHandle<ResourceType>& handle) {
                auto& pool = getPool<ResourceType>();

                // if value is out of range discard it
                if (handle.id >=pool.slots.size()) { 
                    core::Logger::log(
                        core::LogType::Warning,
                        true,
                        "ResourceManager: failed to destroy object with id={} - out of range!",
                        handle.id
                    );
                    handle = VOLT_INVALID_RESOURCE_HANDLE<ResourceType>;
                    return;
                }

                auto& slot = pool.slots[handle.id];

                // validate handle gen matches current slot
                if (slot.alive && slot.generation == handle.gen) {
                    slot.resource.reset();
                    slot.alive = false;
                    slot.generation++;
                    pool.freeIndices.push_back(handle.id);
                }
                else
                {
                    core::Logger::log(
                        core::LogType::Warning,
                        true,
                        "ResourceManager: failed to destroy object with id={}, gen={} - id and/or gen are invaild!",
                        handle.id,
                        handle.gen
                    );
                    handle = VOLT_INVALID_RESOURCE_HANDLE<ResourceType>;
                }
            }

            // Returns a tempoary ptr to a resource with a given type and handle, returns nullptr if not found
            // NOTE: sets the handle to invaild if found to be stale
            template<typename ResourceType>
            ResourceType* get(ResourceHandle<ResourceType>& handle) {

                if (!handle.isValid()) {
                    return nullptr;
                }

                auto& pool = getPool<ResourceType>();

                if (handle.id < pool.slots.size()) {
                    const auto& slot = pool.slots[handle.id];
                    if (slot.alive && slot.generation == handle.gen) {
                        return slot.resource.get();
                    }
                }

                // null out handle
                handle = VOLT_INVALID_RESOURCE_HANDLE<ResourceType>;
                return nullptr;
            }

            template<typename ResourceType>
            void clearPool() {
                auto& pool = getPool<ResourceType>();
                pool.slots.clear();
                pool.freeIndices.clear();
            }

            void shutdown() {
                clearPool<Font>();
                clearPool<Mesh>();
                clearPool<Shader>();
                clearPool<Texture>();
                clearPool<Pipeline>();
            }
    };

}
