#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace volt::graphics {

    struct Transform {
        glm::dvec3 position{0.0, 0.0, 0.0};
        glm::dvec3 rotation{0.0, 0.0, 0.0}; // pitch, yaw. roll in degrees
        glm::dvec3 scale{1.0, 1.0, 1.0};

        glm::dmat4 getMatrixDouble() const {
            glm::dmat4 m{1.0};
            m = glm::translate(m, position);
            m = glm::rotate(m, glm::radians(rotation.x), glm::dvec3(1.0, 0.0, 0.0));
            m = glm::rotate(m, glm::radians(rotation.y), glm::dvec3(0.0, 1.0, 0.0));
            m = glm::rotate(m, glm::radians(rotation.z), glm::dvec3(0.0, 0.0, 1.0));
            m = glm::scale(m, scale);
            return m;
        }

        glm::mat4 getRelativeMatrix(const glm::dvec3& cameraPos) const {
            glm::dvec3 relPos = position - cameraPos; // subtract double precision first

            glm::dmat4 m{1.0};
            m = glm::translate(m, relPos);
            m = glm::rotate(m, glm::radians(rotation.x), glm::dvec3(1.0, 0.0, 0.0));
            m = glm::rotate(m, glm::radians(rotation.y), glm::dvec3(0.0, 1.0, 0.0));
            m = glm::rotate(m, glm::radians(rotation.z), glm::dvec3(0.0, 0.0, 1.0));
            m = glm::scale(m, scale);

            return static_cast<glm::mat4>(m);    
        }



    };

}
