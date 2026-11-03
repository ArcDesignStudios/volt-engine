#pragma once

#include <algorithm>
#include <cstdint>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace volt::core::ecs {

    using EntityID = uint32_t;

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

            EntityID createEntity() {
                return m_nextID++;
            }

            template <typename T, typename... Args>
            void addComponent(EntityID entity, Args&&... args) {
                auto& pool = this->getPool<T>();
                pool.add(entity, T(std::forward<Args>(args)...));
            }

            template<typename T>
            T* getComponent(EntityID entity) {
                std::type_index typeID = typeid(T);

                auto it = m_pools.find(typeID);
                if (it == m_pools.end()) {
                    return nullptr;
                }
                return static_cast<ComponentPool<T>*>(it->second.get())->get(entity);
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

            void destroyEntity(EntityID entity) {
                for (auto& pair : m_pools) {
                    pair.second->remove(entity);
                }
            }

    };
}
