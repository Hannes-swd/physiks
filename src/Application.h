#pragma once
#include <scene/Scene.h>
#include <physics/PhysicsWorld.h>
#include <rendering/Renderer.h>
#include <ui/UIManager.h>
#include <persistence/Database.h>
#include <rendering/Camera.h>

struct GLFWwindow;

class Application {
public:
    bool init();
    void run();
    void shutdown();

private:
    GLFWwindow* window_  = nullptr;
    int         winW_    = 1600;
    int         winH_    = 900;

    Scene       scene_;
    PhysicsWorld physics_;
    Renderer    renderer_;
    UIManager   ui_;
    Database    db_;
    Camera      camera_;

    RenderSettings renderSettings_;

    // Input state
    double lastMouseX_ = 0, lastMouseY_ = 0;
    bool   leftDown_   = false;
    bool   rightDown_  = false;
    bool   middleDown_ = false;

    bool draggingObject_ = false;
    int  dragObjectId_   = -1;
    float dragPlaneY_   = 0.0f;

    double lastTime_ = 0.0;
    double fpsTimer_ = 0.0;
    int    frameCount_= 0;
    float  currentFPS_= 0.0f;

    // GLFW callbacks (static → forward to instance)
    static void cbFramebufferSize(GLFWwindow*, int w, int h);
    static void cbMouseButton(GLFWwindow*, int btn, int action, int mods);
    static void cbCursorPos(GLFWwindow*, double x, double y);
    static void cbScroll(GLFWwindow*, double dx, double dy);
    static void cbKey(GLFWwindow*, int key, int scancode, int action, int mods);

    void onMouseButton(int btn, int action, int mods);
    void onCursorPos(double x, double y);
    void onScroll(double dy);
    void onKey(int key, int action, int mods);
    void onResize(int w, int h);

    // Picking
    int  pickObject(double mx, double my);
    void startDrag(int objId, double mx, double my);
    void updateDrag(double mx, double my);
    void endDrag();

    static Application* s_instance;
};
