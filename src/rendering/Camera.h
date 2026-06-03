#pragma once
#include <glm/glm.hpp>

class Camera {
public:
    // Orbital camera params
    float     radius  = 20.0f;
    float     theta   = 0.5f;   // horizontal angle (rad)
    float     phi     = 0.7f;   // vertical angle (rad, clamped)
    glm::vec3 target  = {0.f, 0.f, 0.f};

    float fovDeg = 60.0f;
    float nearZ  = 0.1f;
    float farZ   = 1000.0f;

    // Orbit with mouse delta
    void orbit(float dx, float dy, float sensitivity = 0.005f);
    // Pan with mouse delta
    void pan(float dx, float dy, float sensitivity = 0.02f);
    // Zoom
    void zoom(float delta);

    glm::vec3 position() const;
    glm::mat4 view()     const;
    glm::mat4 projection(float aspect) const;

    // Unproject screen coords → world ray (normalized)
    glm::vec3 screenToRay(float sx, float sy, float width, float height) const;

private:
    static constexpr float kMinPhi = 0.05f;
    static constexpr float kMaxPhi = 3.09f; // almost PI
};
