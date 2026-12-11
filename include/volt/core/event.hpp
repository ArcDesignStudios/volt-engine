#pragma once

#include <functional>
#include <typeindex>
#include <unordered_map>
#include <vector>
#include <any>

#include "volt/core/log.hpp"

namespace volt::core {

    struct Event {
        virtual ~Event() = default;
    };

    namespace events {
        struct VoidResponse {};
    }

    class EventBus {
        using EventCallback = std::function<void(const void*)>;

        private:

            std::unordered_map<std::type_index, std::vector<EventCallback>> m_listeners;
            std::unordered_map<std::type_index, std::function<std::any(const void*)>> m_queryHandlers;

        public:

            template<typename EventType>
            void publish(const EventType& event) {
                auto type = std::type_index(typeid(EventType));
                auto it = m_listeners.find(type);
                if (it != m_listeners.end()) {
                    for (const auto& callback : it->second) {
                        callback(&event);
                    }
                }
            }

            template<typename EventType>
            void subscribe(std::function<void(const EventType&)> callback) {
                auto type = std::type_index(typeid(EventType));
                m_listeners[type].push_back([callback](const void* eventPtr) {
                    callback(*static_cast<const EventType*>(eventPtr));
                });
            }

            template<typename RequestType>
            void bindQueryHandler(std::function<typename RequestType::ResponseType(const RequestType&)> handler) {
                auto type = std::type_index(typeid(RequestType));
                m_queryHandlers[type] = [handler](const void* requestPtr) -> std::any {
                    return handler(*static_cast<const RequestType*>(requestPtr));
                };
            }

            // call from any service to request data and get a typed response back
            template<typename RequestType>
            typename RequestType::ResponseType request(const RequestType& requestData) {
                using ResponseType = typename RequestType::ResponseType;
                auto type = std::type_index(typeid(RequestType));
                
                auto it = m_queryHandlers.find(type);
                if (it == m_queryHandlers.end()) {
                    Logger::log(
                        LogType::Warning,
                        true,
                        "No query handler was found for request: {}",
                        typeid(RequestType).name()
                    );
                    return ResponseType{};
                }

                return std::any_cast<ResponseType>(it->second(&requestData));
            }

    };

};
