#pragma once

#include <memory>
#include <utility>
#include <vector>

#include <glm/glm.hpp>

#include "volt/ui/ui_types.hpp"

namespace volt::ui {

    class UIElement {

        protected:

            UIElement* m_parent = nullptr;
            std::vector<std::shared_ptr<UIElement>> m_children;

        public:

            bool visible = true;
            bool scaleWithScreen = true;
            int zIndex{0};
            glm::vec2 anchor{0.0f, 0.0f};
            glm::vec2 size{100.0f, 100.0f};
            glm::vec2 position{0.0f, 0.0f};

            // Resolved screen-space bounds updated each frame by UIRenderer
            glm::vec2 absolutePosition{0.0f, 0.0f};
            glm::vec2 computedSize{100.0f, 100.0f};

            UIStyle style;

            virtual ~UIElement() = default;

            void removeChild(UIElement* child) {
                std::erase_if(m_children, [child](const auto& ptr) {
                    return ptr.get() == child;
                });
            }

            void addChild(std::shared_ptr<UIElement> child) {
                if (!child || child.get() == this) {
                    return;
                }

                if (child->m_parent) {
                    child->m_parent->removeChild(child.get());
                }

                child->m_parent = this;
                m_children.push_back(std::move(child));
            }

            const std::vector<std::shared_ptr<UIElement>>& getChildren() const {
                return m_children;
            }

            UIElement* getParent() const {
                return m_parent;
            }

    };

}
