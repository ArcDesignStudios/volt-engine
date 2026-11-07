#pragma once

#include <cstdint>

#include "volt/volt_config.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace volt::graphics {

    struct CameraDescriptor {
        float fov = 60.0f;                                     // Degrees
        float aspect_ratio = 16.0f / 9.0f;                     // Width / Height
        float near_plane = 0.1f;                               // Near clipping distance
        float far_plane = 100.0f;                              // Far clipping distance
        
        glm::dvec3 position{0.0f, 0.0f, -3.0f};                 // Default start position
        glm::dvec3 target{0.0f, 0.0f, 0.0f};                    // Point camera looks at
        glm::dvec3 up_vec{0.0f, 1.0f, 0.0f};                    // "Up" direction (+Y by default)
        
        uint16_t viewID = 0;
    };

    class Camera {
    private:
        glm::dvec3 m_position;
        glm::dvec3 m_target;
        glm::dvec3 m_up_vec;

        float m_fov;
        float m_aspect_ratio;
        float m_near_plane;
        float m_far_plane;

        uint16_t m_viewID;

    public:
        // Constructor initializing all parameters from the descriptor struct
        explicit Camera(const CameraDescriptor& desc)
            : m_position(desc.position),
              m_target(desc.target),
              m_up_vec(desc.up_vec),
              m_fov(desc.fov),
              m_aspect_ratio(desc.aspect_ratio),
              m_near_plane(desc.near_plane),
              m_far_plane(desc.far_plane),
              m_viewID(desc.viewID)
        {
        }

        ~Camera() = default;

        void setAspectRatio(float aspect_ratio) { m_aspect_ratio = aspect_ratio; }
        void setPosition(const glm::vec3& position) { m_position = position; }
        void setTarget(const glm::vec3& target) { m_target = target; }
        void setFov(float fov) { m_fov = fov; }
        void setNearPlane(float nearPlane) { m_near_plane = nearPlane;}
        void setFarPlane(float farPlane) { m_far_plane = farPlane;}

        const glm::dvec3& getPosition() const { return m_position; }
        const glm::dvec3& getTarget() const { return m_target; }
        
        glm::mat4 getViewMatrix() const
        {
            glm::dvec3 forward = glm::normalize(m_target - m_position);

            // view matrix origin at (0,0,0) because
            // world objects subtract m_position in Transform::getRelativeMatrix()
            glm::dvec3 relTarget = forward; 
            glm::dvec3 relPos{0.0, 0.0, 0.0};

            return static_cast<glm::mat4>(
                glm::lookAt(relPos, relTarget, glm::dvec3(m_up_vec))
            );
        }

        glm::mat4 getProjectionMatrix(bool homogeneousDepth = false) const
        {
            if (homogeneousDepth) {
                // open gl type
                return glm::perspectiveLH_NO(glm::radians(m_fov), m_aspect_ratio, m_near_plane, m_far_plane);
            }
            return glm::perspective(glm::radians(m_fov), m_aspect_ratio, m_near_plane, m_far_plane);
        }

        uint16_t getViewID() const
        {
            return m_viewID;
        }

    };

} // namespace volt::graphics
