#pragma once
#include <scene/Scene.h>
#include <physics/PhysicsWorld.h>
#include <rendering/Renderer.h>
#include <persistence/Database.h>
#include <string>

struct GLFWwindow;

class UIManager {
public:
    bool init(GLFWwindow* window);
    void shutdown();

    // Call between ImGui::NewFrame() and Render()
    void drawAll(Scene& scene, PhysicsWorld& physics,
                 RenderSettings& rs, Database& db);

    // Returns true if ImGui captured mouse input
    bool wantCaptureMouse()    const;
    bool wantCaptureKeyboard() const;

private:
    // Window states
    bool winSceneParams_  = true;
    bool winObjectList_   = true;
    bool winProperties_   = true;
    bool winSaveLoad_     = true;
    bool winAbout_        = false;

    // Internal helpers
    void drawMenuBar(Scene& scene, PhysicsWorld& physics, Database& db);
    void drawSceneParams(PhysicsWorld& physics, RenderSettings& rs);
    void drawObjectList(Scene& scene);
    void drawProperties(Scene& scene);
    void drawSaveLoad(Scene& scene, PhysicsWorld& physics, Database& db);

    // Saved scene list (refreshed from DB)
    struct SceneEntry { int id; std::string name; std::string date; };
    std::vector<SceneEntry> savedScenes_;
    void refreshSceneList(Database& db);

    // Add-object popup state
    int    addShape_      = 0;
    int    addCount_      = 1;
    float  addSpread_     = 2.0f;
    char   addName_[64]   = "Object";
    char   addObjPath_[512] = "";   // OBJ file path for custom mesh

    // Force-apply state
    glm::vec3 forceVec_  = {0.f, 10.f, 0.f};
    bool      forceOnce_ = true;

    // Save-load state
    char saveName_[128] = "My Scene";
};
