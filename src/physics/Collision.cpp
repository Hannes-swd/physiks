#include "Collision.h"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <limits>

using namespace glm;

// ---------- helpers ----------

static vec3 closestPointOnOBB(const vec3& point,
                               const vec3& center,
                               const vec3 axes[3],
                               const vec3& halfExt)
{
    vec3 d = point - center;
    vec3 q = center;
    for (int i = 0; i < 3; ++i) {
        float dist = dot(d, axes[i]);
        dist = std::clamp(dist, -halfExt[i], halfExt[i]);
        q += dist * axes[i];
    }
    return q;
}

static void getOBBAxesAndHalfExtents(const SceneObject& obj,
                                     vec3 axes[3],
                                     vec3& halfExt)
{
    mat3 r = mat3_cast(obj.orientation);
    axes[0] = r[0]; axes[1] = r[1]; axes[2] = r[2];
    halfExt = obj.scale * 0.5f;
}

// ---------- Sphere vs Sphere ----------

static std::optional<ContactManifold> sphereVsSphere(const SceneObject& a,
                                                      const SceneObject& b)
{
    float rA = a.scale.x * 0.5f;
    float rB = b.scale.x * 0.5f;
    vec3  d  = a.position - b.position;
    float dist = length(d);
    float totalR = rA + rB;

    if (dist >= totalR || dist < 1e-6f) return std::nullopt;

    ContactManifold m;
    m.normal       = d / dist;          // points from B to A
    m.depth        = totalR - dist;
    m.contactPoint = b.position + m.normal * rB;
    return m;
}

// ---------- Sphere vs OBB ----------

static std::optional<ContactManifold> sphereVsBox(const SceneObject& sphere,
                                                   const SceneObject& box)
{
    float rS = sphere.scale.x * 0.5f;

    vec3 axes[3];
    vec3 halfExt;
    getOBBAxesAndHalfExtents(box, axes, halfExt);

    vec3 closest = closestPointOnOBB(sphere.position, box.position, axes, halfExt);
    vec3 d       = sphere.position - closest;
    float dist   = length(d);

    if (dist >= rS) return std::nullopt;

    ContactManifold m;
    if (dist < 1e-6f) {
        // sphere center inside box — use shortest face
        m.normal = vec3(0, 1, 0);
        m.depth  = rS;
    } else {
        m.normal = d / dist;
        m.depth  = rS - dist;
    }
    m.contactPoint = closest;
    return m;
}

// ---------- OBB vs OBB (SAT) ----------

static bool satTest(const vec3& axis,
                    const vec3& halfA, const vec3 axesA[3],
                    const vec3& halfB, const vec3 axesB[3],
                    const vec3& translation,
                    float& depth)
{
    float axLen = length(axis);
    if (axLen < 1e-6f) return true; // degenerate axis — skip

    vec3 ax = axis / axLen;

    float pA = 0, pB = 0;
    for (int i = 0; i < 3; ++i) {
        pA += std::abs(dot(axesA[i] * halfA[i], ax));
        pB += std::abs(dot(axesB[i] * halfB[i], ax));
    }

    float dist = std::abs(dot(translation, ax));
    float overlap = pA + pB - dist;
    if (overlap <= 0) return false;
    depth = overlap;
    return true;
}

static std::optional<ContactManifold> boxVsBox(const SceneObject& a,
                                                const SceneObject& b)
{
    vec3 axA[3], axB[3], heA, heB;
    getOBBAxesAndHalfExtents(a, axA, heA);
    getOBBAxesAndHalfExtents(b, axB, heB);

    vec3 trans = b.position - a.position;

    float minDepth = std::numeric_limits<float>::max();
    vec3  bestAxis;

    auto test = [&](vec3 ax) -> bool {
        float d;
        if (!satTest(ax, heA, axA, heB, axB, trans, d)) return false;
        if (d < minDepth) { minDepth = d; bestAxis = ax; }
        return true;
    };

    // 15 SAT axes
    for (int i = 0; i < 3; ++i) {
        if (!test(axA[i])) return std::nullopt;
        if (!test(axB[i])) return std::nullopt;
    }
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            vec3 cross = glm::cross(axA[i], axB[j]);
            if (!test(cross)) return std::nullopt;
        }

    // Ensure normal points from B to A
    if (dot(bestAxis, a.position - b.position) < 0)
        bestAxis = -bestAxis;

    ContactManifold m;
    m.normal       = normalize(bestAxis);
    m.depth        = minDepth;
    m.contactPoint = a.position - m.normal * (heA.x); // approximate
    return m;
}

// ---------- public interface ----------

std::optional<ContactManifold> Collision::test(SceneObject& a, SceneObject& b) {
    bool aSphere = (a.shape == ShapeType::Sphere || a.shape == ShapeType::Capsule);
    bool bSphere = (b.shape == ShapeType::Sphere || b.shape == ShapeType::Capsule);

    if (aSphere && bSphere)   return sphereVsSphere(a, b);
    if (aSphere && !bSphere)  return sphereVsBox(a, b);
    if (!aSphere && bSphere) {
        auto m = sphereVsBox(b, a);
        if (m) m->normal = -m->normal;
        return m;
    }
    return boxVsBox(a, b);
}

void Collision::resolve(SceneObject& a, SceneObject& b, const ContactManifold& m) {
    // Positional correction (Baumgarte)
    constexpr float slop  = 0.002f;
    constexpr float k     = 0.6f;
    float totalInvMass = a.invMass + b.invMass;
    if (totalInvMass < 1e-6f) return;

    float correction = std::max(m.depth - slop, 0.0f) / totalInvMass * k;
    a.position += m.normal *  a.invMass * correction;
    b.position -= m.normal *  b.invMass * correction;

    // Impulse-based velocity correction
    vec3 rA = m.contactPoint - a.position;
    vec3 rB = m.contactPoint - b.position;

    mat3 rotA = mat3_cast(a.orientation);
    mat3 rotB = mat3_cast(b.orientation);
    mat3 wiA  = rotA * a.localInvInertia * transpose(rotA);
    mat3 wiB  = rotB * b.localInvInertia * transpose(rotB);

    vec3 vA = a.velocity + cross(a.angularVelocity, rA);
    vec3 vB = b.velocity + cross(b.angularVelocity, rB);
    vec3 relVel = vA - vB;
    float velN = dot(relVel, m.normal);

    if (velN > 0) return; // separating

    float e = std::min(a.restitution, b.restitution);

    float rACrossN = dot(cross(wiA * cross(rA, m.normal), rA), m.normal);
    float rBCrossN = dot(cross(wiB * cross(rB, m.normal), rB), m.normal);
    float denom = totalInvMass + rACrossN + rBCrossN;

    float j = -(1.0f + e) * velN / denom;

    vec3 impulse = j * m.normal;
    if (a.invMass > 0) {
        a.velocity        += impulse * a.invMass;
        a.angularVelocity += wiA * cross(rA, impulse);
    }
    if (b.invMass > 0) {
        b.velocity        -= impulse * b.invMass;
        b.angularVelocity -= wiB * cross(rB, impulse);
    }

    // Friction
    vec3 tangent = relVel - velN * m.normal;
    if (length(tangent) > 1e-6f) {
        tangent = normalize(tangent);
        float mu   = (a.friction + b.friction) * 0.5f;
        float jt   = -dot(relVel, tangent) / denom;
        jt = std::clamp(jt, -std::abs(j) * mu, std::abs(j) * mu);
        vec3 fi = jt * tangent;
        if (a.invMass > 0) {
            a.velocity        += fi * a.invMass;
            a.angularVelocity += wiA * cross(rA, fi);
        }
        if (b.invMass > 0) {
            b.velocity        -= fi * b.invMass;
            b.angularVelocity -= wiB * cross(rB, fi);
        }
    }
}

std::optional<ContactManifold> Collision::testGround(const SceneObject& obj) {
    const vec3 groundNormal = {0.f, 1.f, 0.f};
    const float groundY     = 0.0f;

    float lowestY;
    if (obj.shape == ShapeType::Sphere || obj.shape == ShapeType::Capsule)
        lowestY = obj.position.y - obj.scale.x * 0.5f;
    else
        lowestY = obj.position.y - obj.scale.y * 0.5f;

    float depth = groundY - lowestY;
    if (depth <= 0.0f) return std::nullopt;

    ContactManifold m;
    m.normal       = groundNormal;
    m.depth        = depth;
    m.contactPoint = {obj.position.x, groundY, obj.position.z};
    return m;
}

void Collision::resolveGround(SceneObject& obj, const ContactManifold& m) {
    if (obj.invMass <= 0.0f) return;

    // Separate from ground
    obj.position.y += m.depth;

    // Velocity correction
    vec3 rA = m.contactPoint - obj.position;
    mat3 rot = mat3_cast(obj.orientation);
    mat3 wi  = rot * obj.localInvInertia * transpose(rot);

    vec3 contactVel = obj.velocity + cross(obj.angularVelocity, rA);
    float velN = dot(contactVel, m.normal);

    if (velN > 0) return; // moving away

    float e = obj.restitution;
    float rCrossN = dot(cross(wi * cross(rA, m.normal), rA), m.normal);
    float denom = obj.invMass + rCrossN;

    float j = -(1.0f + e) * velN / denom;
    vec3 impulse = j * m.normal;

    obj.velocity        += impulse * obj.invMass;
    obj.angularVelocity += wi * cross(rA, impulse);

    // Ground friction
    vec3 tanVel  = contactVel - velN * m.normal;
    if (length(tanVel) > 1e-6f) {
        vec3 tangent = normalize(tanVel);
        float mu  = obj.friction * 1.0f;
        float jt  = -dot(contactVel, tangent) / denom;
        jt = std::clamp(jt, -std::abs(j) * mu, std::abs(j) * mu);
        vec3 fi = jt * tangent;
        obj.velocity        += fi * obj.invMass;
        obj.angularVelocity += wi * cross(rA, fi);
    }

    // Stop micro-bouncing
    if (std::abs(obj.velocity.y) < 0.08f) {
        obj.velocity.y = 0.0f;
    }
}
