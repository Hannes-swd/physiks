#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <string>
#include <vector>

enum class ShapeType {
    Sphere = 0,
    Box,
    Cylinder,
    Cone,
    Capsule,
    CustomMesh
};

inline const char* shapeTypeName(ShapeType s) {
    switch (s) {
        case ShapeType::Sphere:     return "Sphere";
        case ShapeType::Box:        return "Box";
        case ShapeType::Cylinder:   return "Cylinder";
        case ShapeType::Cone:       return "Cone";
        case ShapeType::Capsule:    return "Capsule";
        case ShapeType::CustomMesh: return "Custom Mesh";
        default:                    return "Unknown";
    }
}

struct Material {
    glm::vec3 color     = {0.6f, 0.6f, 0.9f};
    float     shininess = 32.0f;
};

struct SceneObject {
    int         id       = -1;
    std::string name     = "Object";
    ShapeType   shape    = ShapeType::Box;
    bool        isStatic = false;

    // --- Transform ---
    glm::vec3 position    = {0.f, 5.f, 0.f};
    glm::vec3 scale       = {1.f, 1.f, 1.f};   // full extents (diameter / height / etc.)
    glm::quat orientation = {1.f, 0.f, 0.f, 0.f};

    // --- Physics state ---
    glm::vec3 velocity        = {0.f, 0.f, 0.f};
    glm::vec3 angularVelocity = {0.f, 0.f, 0.f};

    // --- Physics properties ---
    float mass              = 1.0f;
    float friction          = 0.5f;
    float restitution       = 0.35f;
    float dragCoefficient   = 0.05f;  // user multiplier on top of shape Cd
    float linearDamping     = 0.002f;
    float angularDamping    = 0.01f;

    // --- Force accumulators (per frame) ---
    glm::vec3 forceAccum  = {0.f, 0.f, 0.f};
    glm::vec3 torqueAccum = {0.f, 0.f, 0.f};

    // --- Computed (updated whenever mass/scale/shape changes) ---
    float     invMass         = 1.0f;
    glm::mat3 localInvInertia = glm::mat3(1.0f);

    // --- Visual ---
    Material material;
    bool     selected        = false;
    bool     showVectors     = false;
    bool     recordTrajectory= false;

    std::vector<glm::vec3> trajectory;

    // OBJ import
    std::string meshPath;

    // --- Methods ---
    void updateInertia();
    glm::mat4 getModelMatrix() const;
    float getBoundingRadius() const;
    glm::vec3 getAABBMin() const;
    glm::vec3 getAABBMax() const;
    void applyForce(const glm::vec3& force);
    void applyImpulse(const glm::vec3& impulse, const glm::vec3& contactPoint);
};
