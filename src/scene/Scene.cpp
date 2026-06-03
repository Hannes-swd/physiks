#include "Scene.h"
#include <algorithm>
#include <cstdlib>
#include <cmath>

static const float PI = 3.14159265f;

SceneObject Scene::makeDefault(ShapeType shape, const std::string& name) {
    SceneObject obj;
    obj.id    = nextId++;
    obj.shape = shape;
    obj.name  = name.empty() ? (std::string(shapeTypeName(shape)) + " " + std::to_string(obj.id)) : name;
    obj.position = {0.f, 5.f, 0.f};

    // Shape-specific defaults
    switch (shape) {
        case ShapeType::Sphere:
            obj.scale = {1.f,1.f,1.f};
            obj.material.color = {0.3f,0.5f,0.95f};
            break;
        case ShapeType::Box:
            obj.scale = {1.f,1.f,1.f};
            obj.material.color = {0.85f,0.45f,0.2f};
            break;
        case ShapeType::Cylinder:
            obj.scale = {1.f,2.f,1.f};
            obj.material.color = {0.3f,0.8f,0.4f};
            break;
        case ShapeType::Cone:
            obj.scale = {1.f,2.f,1.f};
            obj.material.color = {0.9f,0.2f,0.3f};
            break;
        case ShapeType::Capsule:
            obj.scale = {1.f,2.f,1.f};
            obj.material.color = {0.8f,0.8f,0.2f};
            break;
        default:
            obj.scale = {1.f,1.f,1.f};
            obj.material.color = {0.7f,0.7f,0.7f};
            break;
    }
    obj.updateInertia();
    return obj;
}

SceneObject& Scene::addObject(ShapeType shape, const std::string& name) {
    objects.push_back(makeDefault(shape, name));
    return objects.back();
}

void Scene::removeObject(int id) {
    objects.erase(std::remove_if(objects.begin(), objects.end(),
        [id](const SceneObject& o){ return o.id == id; }), objects.end());
}

SceneObject* Scene::findById(int id) {
    for (auto& o : objects) if (o.id == id) return &o;
    return nullptr;
}

SceneObject* Scene::getSelected() {
    for (auto& o : objects) if (o.selected) return &o;
    return nullptr;
}

void Scene::selectAll(bool sel) {
    for (auto& o : objects) o.selected = sel;
}

void Scene::selectById(int id, bool exclusive) {
    for (auto& o : objects)
        o.selected = exclusive ? (o.id == id) : (o.selected || o.id == id);
}

void Scene::clearAll() {
    objects.clear();
    nextId = 1;
}

void Scene::duplicateSelected() {
    std::vector<SceneObject> copies;
    for (const auto& o : objects) {
        if (!o.selected) continue;
        SceneObject copy = o;
        copy.id       = nextId++;
        copy.name     = o.name + " (copy)";
        copy.position += glm::vec3(1.0f, 0.5f, 0.0f);
        copy.selected  = false;
        copy.trajectory.clear();
        copies.push_back(copy);
    }
    for (auto& c : copies) objects.push_back(c);
}

void Scene::addBatch(ShapeType shape, int count,
                     const glm::vec3& center, float spread)
{
    for (int i = 0; i < count; ++i) {
        auto& obj = addObject(shape);
        float angle = (2.0f * PI * i) / count;
        float r = spread * ((float)rand() / RAND_MAX * 0.6f + 0.4f);
        obj.position = center + glm::vec3(
            std::cos(angle) * r,
            2.0f + (float)rand() / RAND_MAX * 3.0f,
            std::sin(angle) * r
        );
        // Random color variation
        obj.material.color = glm::vec3(
            0.4f + (float)rand()/RAND_MAX * 0.6f,
            0.4f + (float)rand()/RAND_MAX * 0.6f,
            0.4f + (float)rand()/RAND_MAX * 0.6f
        );
        obj.updateInertia();
    }
}

// ---- Test scenarios ----

void Scene::loadScenarioBallRamp() {
    clearAll();
    // Static tilted ramp — positioned so its surface is well above y=0
    auto& ramp = addObject(ShapeType::Box, "Ramp");
    ramp.isStatic  = true;
    ramp.position  = {0.f, 2.0f, 0.f};
    ramp.scale     = {8.f, 0.4f, 3.f};
    ramp.orientation = glm::quat(glm::vec3(0, 0, glm::radians(15.0f)));
    ramp.material.color = {0.5f, 0.4f, 0.3f};
    ramp.updateInertia();

    // Ball starts at the high end of the ramp
    auto& ball = addObject(ShapeType::Sphere, "Ball");
    ball.position    = {-3.f, 5.5f, 0.f};
    ball.friction    = 0.4f;
    ball.restitution = 0.2f;
    ball.updateInertia();
}

void Scene::loadScenarioWindTest() {
    clearAll();
    // Kugel (Cd=0.47) vs Würfel (Cd=1.05) — der Unterschied wird sichtbar
    struct Entry { ShapeType shape; const char* name; float mass; glm::vec3 color; };
    Entry entries[] = {
        {ShapeType::Sphere,   "Kugel (Cd 0.47)",   1.0f, {0.3f,0.6f,1.0f}},
        {ShapeType::Box,      "Würfel (Cd 1.05)",   1.0f, {0.9f,0.5f,0.2f}},
        {ShapeType::Cylinder, "Zylinder (Cd 0.82)", 1.0f, {0.3f,0.8f,0.4f}},
        {ShapeType::Cone,     "Kegel (Cd 0.50)",    1.0f, {0.9f,0.3f,0.3f}},
    };
    for (int i = 0; i < 4; ++i) {
        auto& obj = addObject(entries[i].shape, entries[i].name);
        obj.position       = {(float)(i-1) * 4.0f - 2.0f, 2.0f, 0.f};
        obj.mass           = entries[i].mass;
        obj.material.color = entries[i].color;
        obj.showVectors    = true;
        obj.updateInertia();
    }
}

void Scene::loadScenarioFreeFall() {
    clearAll();
    ShapeType shapes[] = {ShapeType::Sphere, ShapeType::Box, ShapeType::Cylinder};
    float drags[] = {0.1f, 0.5f, 1.5f};
    const char* names[] = {"Low Drag", "Mid Drag", "High Drag"};
    for (int i = 0; i < 3; ++i) {
        auto& obj = addObject(shapes[i], names[i]);
        obj.position        = {(float)(i-1) * 4.0f, 20.0f, 0.f};
        obj.dragCoefficient = drags[i];
        obj.recordTrajectory= true;
        obj.updateInertia();
    }
}

void Scene::loadScenarioManyObjects() {
    clearAll();
    addBatch(ShapeType::Sphere, 10, {0,8,0}, 8.0f);
    addBatch(ShapeType::Box,    10, {0,15,0},8.0f);
    addBatch(ShapeType::Cylinder,5, {0,20,0},6.0f);
}
