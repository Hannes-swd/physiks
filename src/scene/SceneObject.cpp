#include "SceneObject.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <algorithm>
#include <cmath>

void SceneObject::updateInertia() {
    if (isStatic || mass <= 0.0f) {
        invMass         = 0.0f;
        localInvInertia = glm::mat3(0.0f);
        return;
    }
    invMass = 1.0f / mass;

    glm::mat3 I(0.0f);
    const float m = mass;
    const float w = scale.x, h = scale.y, d = scale.z;

    switch (shape) {
    case ShapeType::Sphere: {
        float r = w * 0.5f;
        float v = 0.4f * m * r * r;
        I = glm::mat3(v);
        break;
    }
    case ShapeType::Box: {
        float ix = (1.f/12.f) * m * (h*h + d*d);
        float iy = (1.f/12.f) * m * (w*w + d*d);
        float iz = (1.f/12.f) * m * (w*w + h*h);
        I[0][0] = ix; I[1][1] = iy; I[2][2] = iz;
        break;
    }
    case ShapeType::Cylinder:
    case ShapeType::Capsule: {
        float r = w * 0.5f;
        float ix = (1.f/12.f) * m * (3*r*r + h*h);
        float iy = 0.5f * m * r * r;
        float iz = ix;
        I[0][0] = ix; I[1][1] = iy; I[2][2] = iz;
        break;
    }
    case ShapeType::Cone: {
        float r = w * 0.5f;
        float ix = (3.f/80.f) * m * (4*r*r + h*h);
        float iy = (3.f/10.f) * m * r * r;
        float iz = ix;
        I[0][0] = ix; I[1][1] = iy; I[2][2] = iz;
        break;
    }
    default:
        I = glm::mat3((1.f/6.f) * m * w * w);
        break;
    }

    localInvInertia = glm::inverse(I);
}

glm::mat4 SceneObject::getModelMatrix() const {
    glm::mat4 T = glm::translate(glm::mat4(1.0f), position);
    glm::mat4 R = glm::toMat4(orientation);
    glm::mat4 S = glm::scale(glm::mat4(1.0f), scale);
    return T * R * S;
}

float SceneObject::getBoundingRadius() const {
    return glm::length(scale) * 0.5f;
}

glm::vec3 SceneObject::getAABBMin() const {
    glm::vec3 half = scale * 0.5f;
    return position - half;
}

glm::vec3 SceneObject::getAABBMax() const {
    glm::vec3 half = scale * 0.5f;
    return position + half;
}

void SceneObject::applyForce(const glm::vec3& force) {
    forceAccum += force;
}

void SceneObject::applyImpulse(const glm::vec3& impulse, const glm::vec3& contactPoint) {
    if (invMass <= 0.0f) return;
    velocity += impulse * invMass;

    glm::vec3 r = contactPoint - position;
    glm::mat3 rotMat = glm::mat3_cast(orientation);
    glm::mat3 worldInvInertia = rotMat * localInvInertia * glm::transpose(rotMat);
    angularVelocity += worldInvInertia * glm::cross(r, impulse);
}
