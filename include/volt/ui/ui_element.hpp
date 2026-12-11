#pragma once

#include <memory>
#include <vector>

#include <glm/glm.hpp>

namespace volt::ui {

    class UIElement {

        protected:

            UIElement* m_parent = nullptr;
            std::vector<std::shared_ptr<UIElement>> m_children;

        public:

            bool visible = true;
            glm::vec2 size{100.0f, 100.0f};
            glm::vec2 position{0.0f, 0.0f};
            glm::vec2 absolutePosition{0.0f, 0.0f};

            virtual ~UIElement() = default;

            // tree utils

            void addChild(std::shared_ptr<UIElement> child) {
                child->m_parent = this;
                m_children.push_back(child);
            }

            const std::vector<std::shared_ptr<UIElement>>& getChildren() const {
                return m_children;
            }

            UIElement* getParent() const {
                return m_parent;
            }

    };

}
