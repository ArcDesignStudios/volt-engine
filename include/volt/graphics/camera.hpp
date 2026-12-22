#pragma once

#include <cmath>
#include <cstdint>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace volt::graphics {

    class Renderer;

    enum class CameraProjectionMode : uint8_t {
        Perspective = 0,
        Orthographic
    };

    struct CameraDescriptor {
        float fov = 60.0f;                                     // Degrees
        float aspect_ratio = 16.0f / 9.0f;                     // Width / Height
        float near_plane = 0.1f;                               // Near clipping distance
        float far_plane = 100.0f;                              // Far clipping distance
        
        glm::dvec3 position{0.0f, 0.0f, -3.0f};                 // Default start position
        glm::dvec3 target{0.0f, 0.0f, 0.0f};                    // Point camera looks at
        glm::dvec3 up_vec{0.0f, 1.0f, 0.0f};                    // "Up" direction (+Y by default)
        CameraProjectionMode mode = CameraProjectionMode::Perspective;
    };

    class Camera {

        private:

            friend class Renderer;

            glm::dvec3 m_position;
            glm::dvec3 m_target;
            glm::dvec3 m_up_vec;
            glm::dvec3 m_rotation{0.0, 0.0, 0.0};                  // Euler angles in degrees (pitch, yaw, roll)

            float m_fov;
            float m_aspect_ratio;
            float m_near_plane;
            float m_far_plane;

            void setAspectRatio(float aspect_ratio) { m_aspect_ratio = aspect_ratio; }

        public:
            // Constructor initializing all parameters from the descriptor struct
            explicit Camera(const CameraDescriptor& desc)
                : m_position(desc.position),
                  m_target(desc.target),
                  m_up_vec(desc.up_vec),
                  m_fov(desc.fov),
                  m_aspect_ratio(desc.aspect_ratio),
                  m_near_plane(desc.near_plane),
                  m_far_plane(desc.far_plane)
            {
            }

            ~Camera() = default;
 
            void setPosition(const glm::dvec3& position) { m_position = position; }
            void setTarget(const glm::dvec3& target) { m_target = target; }
            void setFov(float fov) { m_fov = fov; }
            void setNearPlane(float nearPlane) { m_near_plane = nearPlane; }
            void setFarPlane(float farPlane) { m_far_plane = farPlane; }

            void setRotation(const glm::dvec3& eulerDegrees)
            {
                m_rotation = eulerDegrees;

                double clampedPitch = glm::clamp(eulerDegrees.x, -89.9, 89.9);
                double pitch = glm::radians(clampedPitch);
                double yaw   = glm::radians(eulerDegrees.y);
                double roll  = glm::radians(eulerDegrees.z);

                glm::dvec3 forward;
                forward.x = std::sin(yaw) * std::cos(pitch);
                forward.y = std::sin(pitch);
                forward.z = std::cos(yaw) * std::cos(pitch);
                forward = glm::normalize(forward);

                glm::dvec3 worldUp{0.0, 1.0, 0.0};
                glm::dvec3 right = glm::normalize(glm::cross(worldUp, forward));
                glm::dvec3 up    = glm::cross(forward, right);

                if (roll != 0.0) {
                    up = up * std::cos(roll) + right * std::sin(roll);
                }

                m_up_vec = glm::normalize(up);
                m_target = m_position + forward;
            }

            const glm::dvec3& getPosition() const { return m_position; }
            const glm::dvec3& getTarget() const { return m_target; }
            const glm::dvec3& getRotation() const { return m_rotation; }
            
            glm::mat4 getViewMatrix() const
            {
                glm::dvec3 forward = glm::normalize(m_target - m_position);

                // view matrix origin at (0,0,0) because
                // world objects subtract m_position in Transform::getRelativeMatrix()
                glm::dvec3 relTarget = forward; 
                glm::dvec3 relPos{0.0, 0.0, 0.0};

                return static_cast<glm::mat4>(
                    glm::lookAtLH(relPos, relTarget, glm::dvec3(m_up_vec))
                );
            }

            glm::mat4 getProjectionMatrix(bool homogeneousDepth = false) const
            {
                if (homogeneousDepth) {
                    // open gl type
                    return glm::perspectiveLH_NO(glm::radians(m_fov), m_aspect_ratio, m_near_plane, m_far_plane);
                }
                return glm::perspectiveLH_ZO(glm::radians(m_fov), m_aspect_ratio, m_near_plane, m_far_plane);
            }

    };

} // namespace volt::graphics
