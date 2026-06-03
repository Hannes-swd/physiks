#pragma once
#include <scene/SceneObject.h>
#include <physics/PhysicsWorld.h>
#include <string>
#include <vector>

struct SavedScene {
    int         id;
    std::string name;
    std::string createdAt;
};

class Database {
public:
    bool open(const std::string& path = "physiks.db");
    void close();
    bool isOpen() const { return db_ != nullptr; }

    // Scene persistence
    bool saveScene(const std::string& name,
                   const std::vector<SceneObject>& objects,
                   const PhysicsSettings& settings);

    bool loadScene(int sceneId,
                   std::vector<SceneObject>& objects,
                   PhysicsSettings& settings);

    std::vector<SavedScene> listScenes();
    bool deleteScene(int sceneId);

    // Object templates
    bool saveTemplate(const std::string& name, const SceneObject& obj);
    std::vector<SceneObject> listTemplates();
    bool deleteTemplate(int tplId);

    std::string lastError() const { return lastError_; }

private:
    void* db_ = nullptr;   // sqlite3*
    std::string lastError_;

    bool execSQL(const std::string& sql);
    bool createSchema();
};
