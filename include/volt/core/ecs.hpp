#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace volt::core::ecs {

    using EntityID = uint32_t;

    struct EntityHandle {
        EntityID id = 0;
        uint32_t gen = 0;

        [[nodiscard]] bool isValid() const {
            return id != std::numeric_limits<EntityID>::max() || gen != 0;
        }

        bool operator==(const EntityHandle& other) const {
            return id == other.id && gen == other.gen;
        }

        bool operator!=(const EntityHandle& other) const {
            return !(*this == other);
        }

    };

    inline constexpr EntityHandle VOLT_INVALID_ENTITY_HANDLE{0, 0};

    struct IComponentPool {

        public:

            virtual ~IComponentPool() = default;
            virtual void remove(EntityID entity) = 0;

    };

    template <typename T>
    class ComponentPool : public IComponentPool {

        private:

            std::vector<T> m_componentData;
            std::vector<EntityID> m_entities;

            // sparse lookup map
            std::unordered_map<EntityID, size_t> m_entityToIndex;

        public:

            void add(EntityID entity, T component) {
                size_t newIndex = m_componentData.size();
                m_componentData.push_back(std::move(component));
                m_entities.push_back(entity);
                m_entityToIndex[entity] = newIndex;
            }

            T* get(EntityID entity) {
                auto it = m_entityToIndex.find(entity);
                if (it == m_entityToIndex.end()) {
                    return nullptr;
                }

                return &m_componentData[it->second];
            }

            void remove(EntityID entity) override {
                auto it = m_entityToIndex.find(entity);
                if (it == m_entityToIndex.end()) {
                    return;
                }

                size_t indexToRemove = it->second;
                size_t lastIndex = m_componentData.size() - 1;

                // swap and pop to avoid vector shifting
                if (indexToRemove != lastIndex) {
                    m_componentData[indexToRemove] = std::move(m_componentData[lastIndex]);
                    m_entities[indexToRemove] = m_entities[lastIndex];
                    m_entityToIndex[m_entities[indexToRemove]] = indexToRemove;
                }

                m_componentData.pop_back();
                m_entities.pop_back();
                m_entityToIndex.erase(entity);
            }

            const std::vector<T>& getDataVector() const {
                return m_componentData;
            }

            const std::vector<EntityID>& getEntitiesVector() const {
                return m_entities;
            }
    };



    class VoltECS {

        private:

            std::vector<uint32_t> m_generations;
            std::vector<EntityID> m_freeIDs;
            std::vector<EntityID> m_activeEntities;
            std::unordered_map<EntityID, size_t> m_activeEntityToID;
            EntityID m_nextID = 0;

            std::unordered_map<std::type_index, std::unique_ptr<IComponentPool>> m_pools;

            // Get pool for type T (create one if it doesn't exist)
            template<typename T>
            ComponentPool<T>& getPool() {
                std::type_index typeID = typeid(T);

                auto it = m_pools.find(typeID);
                if (it == m_pools.end()) {

                    auto newPool = std::make_unique<ComponentPool<T>>();
                    ComponentPool<T>* rawPtr = newPool.get();

                    m_pools[typeID] = std::move(newPool);
                    return *rawPtr;
                }
                return static_cast<ComponentPool<T>*>(it->second.get());
            }

        public:

            EntityHandle createEntity() {
                EntityID id;
                
                // check if any stale ids are ready to be reused
                if (!m_freeIDs.empty()) {
                    id = m_freeIDs.back();
                    m_freeIDs.pop_back();
                } else {
                    id = static_cast<EntityID>(m_generations.size());
                    m_generations.emplace_back(1); // gen defaults to 1
                }

                size_t activeIndex = m_activeEntities.size();
                m_activeEntities.push_back(id);
                m_activeEntityToID[id] = activeIndex;

                return EntityHandle{id, m_generations[id]};
                
            }

            [[nodiscard]] bool isEntityValid(EntityHandle handle) const {
                if (!handle.isValid() || handle.id >= m_generations.size()) {
                    return false;
                }

                return m_generations[handle.id] == handle.gen;
            }

            void destroyEntity(EntityHandle handle) {
                if (!this->isEntityValid(handle)) {
                    return;
                }

                for (auto& pair : m_pools) {
                    pair.second->remove(handle.id);
                }

                // remove from active entities list using swap and pop for fast removal
                auto it = m_activeEntityToID.find(handle.id);
                if (it != m_activeEntityToID.end()) {
                    size_t indexToRemove = it->second;
                    size_t lastIndex = m_activeEntities.size() - 1;

                    if (indexToRemove != lastIndex) {
                        EntityID lastEntityID = m_activeEntities[lastIndex];
                        m_activeEntities[indexToRemove] = lastEntityID;
                        m_activeEntityToID[lastEntityID] = indexToRemove;
                    }

                    m_activeEntities.pop_back();
                    m_activeEntityToID.erase(handle.id);
                }

                uint32_t& gen = m_generations[handle.id];
                gen++;

                m_freeIDs.push_back(handle.id);
            }

            template <typename T, typename... Args>
            void addComponent(EntityHandle handle, Args&&... args) {
                if (!this->isEntityValid(handle)) {
                    return;
                }

                auto& pool = this->getPool<T>();
                pool.add(handle.id, T(std::forward<Args>(args)...));
            }

            template<typename T>
            T* getComponent(EntityHandle handle) {
                if (!this->isEntityValid(handle)) {
                    return nullptr;
                }

                std::type_index typeID = typeid(T);

                auto it = m_pools.find(typeID);
                if (it == m_pools.end()) {
                    return nullptr;
                }
                return static_cast<ComponentPool<T>*>(it->second.get())->get(handle.id);
            }

            template<typename T>
            ComponentPool<T>* getPool() {
                std::type_index typeID = typeid(T);

                auto it = m_pools.find(typeID);
                if (it == m_pools.end()) {
                    return nullptr;
                }

                return static_cast<ComponentPool<T>*>(it->second.get());
            } 

    };
}
