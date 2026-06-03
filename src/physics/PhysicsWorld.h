#pragma once
#include <scene/SceneObject.h>
#include <vector>
#include <glm/glm.hpp>

struct PhysicsSettings {
    float     gravity    = 9.81f;
    glm::vec3 wind       = {0.f, 0.f, 0.f};
    float     timeScale  = 1.0f;
    bool      paused     = false;
};

class PhysicsWorld {
public:
    PhysicsSettings settings;

    void step(std::vector<SceneObject>& objects, float dt);

    // Helpers
    void applyForceToObject(SceneObject& obj, const glm::vec3& force);
    void applyImpulseToObject(SceneObject& obj, const glm::vec3& impulse,
                              const glm::vec3& contactPoint = {0,0,0});

private:
    void integrateBody(SceneObject& obj, float dt);
    void detectAndResolveCollisions(std::vector<SceneObject>& objects);
    void applyGroundCollisions(std::vector<SceneObject>& objects);
};
