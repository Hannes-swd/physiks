#pragma once
#include <scene/SceneObject.h>
#include <vector>
#include <string>

class Scene {
public:
    std::vector<SceneObject> objects;
    int nextId = 1;

    SceneObject& addObject(ShapeType shape, const std::string& name = "");
    void removeObject(int id);
    SceneObject* findById(int id);
    SceneObject* getSelected();

    void selectAll(bool sel);
    void selectById(int id, bool exclusive = true);
    void clearAll();

    // Duplicate selected
    void duplicateSelected();

    // Batch add
    void addBatch(ShapeType shape, int count,
                  const glm::vec3& center, float spread);

    // Built-in test scenarios
    void loadScenarioBallRamp();
    void loadScenarioWindTest();
    void loadScenarioFreeFall();
    void loadScenarioManyObjects();

private:
    SceneObject makeDefault(ShapeType shape, const std::string& name);
};
