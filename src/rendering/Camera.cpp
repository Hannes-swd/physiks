#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

using namespace glm;

void Camera::orbit(float dx, float dy, float sensitivity) {
    theta += dx * sensitivity;
    phi    = std::clamp(phi + dy * sensitivity, kMinPhi, kMaxPhi);
}

void Camera::pan(float dx, float dy, float sensitivity) {
    vec3 pos  = position();
    vec3 fwd  = normalize(target - pos);
    vec3 right= normalize(cross(fwd, vec3(0,1,0)));
    vec3 up   = cross(right, fwd);
    target   -= right * dx * sensitivity * radius * 0.05f;
    target   += up    * dy * sensitivity * radius * 0.05f;
}

void Camera::zoom(float delta) {
    radius = std::clamp(radius - delta * radius * 0.1f, 0.5f, 500.0f);
}

vec3 Camera::position() const {
    float sinPhi = std::sin(phi);
    return target + vec3(
        sinPhi * std::sin(theta),
        std::cos(phi),
        sinPhi * std::cos(theta)
    ) * radius;
}

mat4 Camera::view() const {
    return lookAt(position(), target, vec3(0,1,0));
}

mat4 Camera::projection(float aspect) const {
    return perspective(radians(fovDeg), aspect, nearZ, farZ);
}

vec3 Camera::screenToRay(float sx, float sy, float width, float height) const {
    float ndcX = (2.0f * sx) / width  - 1.0f;
    float ndcY = 1.0f - (2.0f * sy)  / height;

    float aspect = width / height;
    mat4  proj   = projection(aspect);
    mat4  viewM  = view();

    mat4 invVP = inverse(proj * viewM);
    vec4 near4  = invVP * vec4(ndcX, ndcY, -1.0f, 1.0f);
    vec4 far4   = invVP * vec4(ndcX, ndcY,  1.0f, 1.0f);
    near4 /= near4.w;
    far4  /= far4.w;

    return normalize(vec3(far4 - near4));
}
