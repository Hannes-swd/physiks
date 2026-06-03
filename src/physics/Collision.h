#pragma once
#include <scene/SceneObject.h>
#include <glm/glm.hpp>
#include <optional>

struct ContactManifold {
    glm::vec3 normal;        // from B into A (push A in this direction)
    float     depth;
    glm::vec3 contactPoint;
};

namespace Collision {
    std::optional<ContactManifold> test(SceneObject& a, SceneObject& b);
    void resolve(SceneObject& a, SceneObject& b, const ContactManifold& m);

    // Ground plane (y=0, normal=(0,1,0))
    std::optional<ContactManifold> testGround(const SceneObject& obj);
    void resolveGround(SceneObject& obj, const ContactManifold& m);
}
