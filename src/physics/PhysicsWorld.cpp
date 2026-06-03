#include "PhysicsWorld.h"
#include "Collision.h"
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <algorithm>
#include <cmath>

using namespace glm;

// Maximum allowed speed / angular speed to prevent runaway dynamics
static constexpr float kMaxSpeed    = 200.0f;
static constexpr float kMaxOmega    = 100.0f;

static bool hasNaN(const vec3& v) {
    return !(v.x == v.x) || !(v.y == v.y) || !(v.z == v.z);
}

void PhysicsWorld::step(std::vector<SceneObject>& objects, float dt) {
    if (settings.paused || dt <= 0.0f) return;

    dt = std::min(dt * settings.timeScale, 0.05f); // cap at 50ms

    for (auto& obj : objects)
        integrateBody(obj, dt);

    detectAndResolveCollisions(objects);
    applyGroundCollisions(objects);

    for (auto& obj : objects) {
        if (obj.isStatic) continue;

        // Safety: recover from NaN (can happen with extreme parameter values)
        if (hasNaN(obj.position) || hasNaN(obj.velocity)) {
            obj.position        = {0.f, 5.f, 0.f};
            obj.velocity        = {};
            obj.angularVelocity = {};
            obj.orientation     = {1.f, 0.f, 0.f, 0.f};
        }

        // Trajectory recording
        if (obj.recordTrajectory) {
            if (obj.trajectory.empty() ||
                distance(obj.position, obj.trajectory.back()) > 0.05f)
                obj.trajectory.push_back(obj.position);
            constexpr int maxTrace = 500;
            if ((int)obj.trajectory.size() > maxTrace)
                obj.trajectory.erase(obj.trajectory.begin(),
                                     obj.trajectory.begin() + 100);
        }
    }
}

// Physical drag coefficient per shape (realistic aerodynamics)
static float shapeCd(ShapeType s) {
    switch (s) {
        case ShapeType::Sphere:   return 0.47f;
        case ShapeType::Box:      return 1.05f;
        case ShapeType::Cylinder: return 0.82f;
        case ShapeType::Cone:     return 0.50f;
        case ShapeType::Capsule:  return 0.47f;
        default:                  return 0.80f;
    }
}

// Approximate frontal cross-section area
static float frontalArea(const SceneObject& obj) {
    if (obj.shape == ShapeType::Sphere || obj.shape == ShapeType::Capsule) {
        float r = obj.scale.x * 0.5f;
        return 3.14159f * r * r;
    }
    // Box / Cylinder / Cone — use XZ cross section
    return obj.scale.x * obj.scale.z;
}

void PhysicsWorld::integrateBody(SceneObject& obj, float dt) {
    if (obj.isStatic || obj.mass <= 0.0f) return;

    // --- Linear forces ---
    vec3 force = obj.forceAccum;
    force.y   -= settings.gravity * obj.mass;

    // Unified aerodynamic force:
    //   F = 0.5 * rho * Cd_shape * userDrag * Area * |v_rel|^2 * dir(v_rel)
    // where v_rel = object_velocity - wind  (relative to air)
    // This correctly handles both drag (wind=0) and wind push (velocity=0).
    //
    // rhoEff scales air density for a playable feel (full 1.225 kg/m³ makes
    // even small objects fall in slow-motion):
    const float rhoEff = 0.25f;   // effective air density for gameplay
    float Cd   = shapeCd(obj.shape) * std::max(obj.dragCoefficient, 0.0f);
    float area = frontalArea(obj);

    vec3  relVel   = obj.velocity - settings.wind;
    float relSpeed = length(relVel);
    if (relSpeed > 0.01f)
        force -= normalize(relVel) * (0.5f * rhoEff * Cd * area * relSpeed * relSpeed);

    // Clamp extreme forces
    float fm = length(force);
    if (fm > 1e4f) force *= 1e4f / fm;

    // Semi-implicit Euler
    obj.velocity += (force * obj.invMass) * dt;
    obj.velocity *= std::pow(1.0f - std::min(obj.linearDamping, 0.99f), dt);

    float spd = length(obj.velocity);
    if (spd > kMaxSpeed) obj.velocity *= kMaxSpeed / spd;

    obj.position += obj.velocity * dt;

    // --- Angular dynamics ---
    mat3 rotMat    = mat3_cast(obj.orientation);
    mat3 worldInvI = rotMat * obj.localInvInertia * transpose(rotMat);

    vec3 angAcc = worldInvI * obj.torqueAccum;

    obj.angularVelocity += angAcc * dt;
    obj.angularVelocity *= std::pow(1.0f - std::min(obj.angularDamping, 0.99f), dt);

    float om = length(obj.angularVelocity);
    if (om > kMaxOmega) obj.angularVelocity *= kMaxOmega / om;

    if (om > 1e-6f) {
        quat spin(0.0f, obj.angularVelocity * (0.5f * dt));
        obj.orientation += spin * obj.orientation;
        obj.orientation  = normalize(obj.orientation);
    }

    obj.forceAccum  = {};
    obj.torqueAccum = {};
}

// Check if a static object is directly below 'obj' to avoid double-resolving
// with the y=0 ground plane when a static floor box is already handling it.
static bool staticObjectBelow(const SceneObject& obj,
                               const std::vector<SceneObject>& objects)
{
    float lowestY = obj.position.y - obj.scale.y * 0.5f;
    // Broad check: is any static object whose top surface is near lowestY?
    for (const auto& o : objects) {
        if (!o.isStatic || o.id == obj.id) continue;
        float topY = o.position.y + o.scale.y * 0.5f;
        // Within 0.1 units means a static floor is handling this
        if (std::abs(topY - lowestY) < 0.15f) return true;
    }
    return false;
}

void PhysicsWorld::detectAndResolveCollisions(std::vector<SceneObject>& objects) {
    int n = (int)objects.size();
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            auto& a = objects[i];
            auto& b = objects[j];
            if (a.isStatic && b.isStatic) continue;

            // Broad-phase AABB
            vec3 aMin = a.getAABBMin(), aMax = a.getAABBMax();
            vec3 bMin = b.getAABBMin(), bMax = b.getAABBMax();
            if (aMax.x < bMin.x || aMin.x > bMax.x) continue;
            if (aMax.y < bMin.y || aMin.y > bMax.y) continue;
            if (aMax.z < bMin.z || aMin.z > bMax.z) continue;

            auto m = Collision::test(a, b);
            if (m) Collision::resolve(a, b, *m);
        }
    }
}

// Override ground test: skip if a static object is already acting as floor
void PhysicsWorld::applyGroundCollisions(std::vector<SceneObject>& objects) {
    for (auto& obj : objects) {
        if (obj.isStatic) continue;
        // Don't apply y=0 ground if a static box is already the floor for this object
        if (staticObjectBelow(obj, objects)) continue;
        auto gm = Collision::testGround(obj);
        if (gm) Collision::resolveGround(obj, *gm);
    }
}

void PhysicsWorld::applyForceToObject(SceneObject& obj, const glm::vec3& force) {
    obj.forceAccum += force;
}

void PhysicsWorld::applyImpulseToObject(SceneObject& obj, const glm::vec3& impulse,
                                         const glm::vec3& cp) {
    obj.applyImpulse(impulse, (cp == glm::vec3{}) ? obj.position : cp);
}
