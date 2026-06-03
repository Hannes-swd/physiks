#include "Application.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <limits>

Application* Application::s_instance = nullptr;

// ---- GLFW callbacks ----
void Application::cbFramebufferSize(GLFWwindow*, int w, int h) { s_instance->onResize(w,h); }
void Application::cbMouseButton(GLFWwindow*, int b, int a, int m){ s_instance->onMouseButton(b,a,m); }
void Application::cbCursorPos(GLFWwindow*, double x, double y)  { s_instance->onCursorPos(x,y); }
void Application::cbScroll(GLFWwindow*, double dx, double dy)   { s_instance->onScroll(dy); }
void Application::cbKey(GLFWwindow*, int k, int sc, int a, int m){ s_instance->onKey(k,a,m); }

// ----------------------------------------------------------------

bool Application::init() {
    s_instance = this;

    if (!glfwInit()) { std::cerr << "GLFW init failed\n"; return false; }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE,        GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES,               4);

    window_ = glfwCreateWindow(winW_, winH_, "physiks - 3D Physics Engine", nullptr, nullptr);
    if (!window_) { std::cerr << "Window creation failed\n"; glfwTerminate(); return false; }

    glfwMakeContextCurrent(window_);
    glfwSwapInterval(0); // no vsync for max FPS measurement

    if (glewInit() != GLEW_OK) { std::cerr << "GLEW init failed\n"; return false; }

    std::cout << "OpenGL: " << glGetString(GL_VERSION) << "\n";
    std::cout << "GPU:    " << glGetString(GL_RENDERER) << "\n";

    glfwSetFramebufferSizeCallback(window_, cbFramebufferSize);
    glfwSetMouseButtonCallback(window_,    cbMouseButton);
    glfwSetCursorPosCallback(window_,      cbCursorPos);
    glfwSetScrollCallback(window_,         cbScroll);
    glfwSetKeyCallback(window_,            cbKey);

    if (!renderer_.init(winW_, winH_))     { std::cerr << "Renderer init failed\n"; return false; }
    if (!ui_.init(window_))                { std::cerr << "UI init failed\n"; return false; }

    db_.open("physiks.db");

    // Default scene — ground is the physics y=0 plane (no static box needed)
    {
        auto& s = scene_.addObject(ShapeType::Sphere, "Ball");
        s.position       = {0.f, 6.f, 0.f};
        s.material.color = {0.3f, 0.6f, 1.0f};
        s.updateInertia();

        auto& b = scene_.addObject(ShapeType::Box, "Box");
        b.position       = {2.f, 4.f, 1.f};
        b.material.color = {0.9f, 0.5f, 0.2f};
        b.updateInertia();

        auto& c = scene_.addObject(ShapeType::Cylinder, "Cylinder");
        c.position       = {-2.f, 5.f, -1.f};
        c.material.color = {0.3f, 0.8f, 0.4f};
        c.updateInertia();
    }

    lastTime_  = glfwGetTime();
    return true;
}

void Application::run() {
    while (!glfwWindowShouldClose(window_)) {
        glfwPollEvents();

        double now = glfwGetTime();
        float  dt  = (float)(now - lastTime_);
        lastTime_  = now;

        // FPS counter
        fpsTimer_  += dt;
        frameCount_++;
        if (fpsTimer_ >= 0.5) {
            currentFPS_ = (float)frameCount_ / (float)fpsTimer_;
            fpsTimer_  = 0; frameCount_ = 0;
        }

        // Physics step
        physics_.step(scene_.objects, dt);

        // Render
        int w = 0, h = 0;
        glfwGetFramebufferSize(window_, &w, &h);
        if (w > 0 && h > 0) {
            renderer_.render(scene_.objects, camera_, w, h,
                             renderSettings_, physics_.settings.wind);
            ui_.drawAll(scene_, physics_, renderSettings_, db_);
        }

        glfwSwapBuffers(window_);
    }
}

void Application::shutdown() {
    db_.close();
    ui_.shutdown();
    renderer_.shutdown();
    glfwDestroyWindow(window_);
    glfwTerminate();
}

// ---- Input handling ----

void Application::onResize(int w, int h) {
    winW_ = w; winH_ = h;
    renderer_.onResize(w, h);
}

void Application::onMouseButton(int btn, int action, int /*mods*/) {
    if (ui_.wantCaptureMouse()) return;

    if (btn == GLFW_MOUSE_BUTTON_LEFT) {
        leftDown_ = (action == GLFW_PRESS);
        if (action == GLFW_PRESS) {
            int id = pickObject(lastMouseX_, lastMouseY_);
            if (id >= 0) {
                scene_.selectById(id, true);
                startDrag(id, lastMouseX_, lastMouseY_);
            } else {
                scene_.selectAll(false);
            }
        } else {
            endDrag();
        }
    }
    if (btn == GLFW_MOUSE_BUTTON_MIDDLE) {
        middleDown_ = (action == GLFW_PRESS);
    }
    if (btn == GLFW_MOUSE_BUTTON_RIGHT) {
        rightDown_ = (action == GLFW_PRESS);
    }
}

void Application::onCursorPos(double x, double y) {
    float dx = (float)(x - lastMouseX_);
    float dy = (float)(y - lastMouseY_);

    if (!ui_.wantCaptureMouse()) {
        if (leftDown_ && draggingObject_) {
            updateDrag(x, y);
        } else if (rightDown_) {
            camera_.orbit(dx, dy);
        } else if (middleDown_) {
            camera_.pan(dx, dy);
        }
    }

    lastMouseX_ = x;
    lastMouseY_ = y;
}

void Application::onScroll(double dy) {
    if (!ui_.wantCaptureMouse())
        camera_.zoom((float)dy);
}

void Application::onKey(int key, int action, int /*mods*/) {
    if (ui_.wantCaptureKeyboard()) return;
    if (action != GLFW_PRESS) return;

    switch (key) {
        case GLFW_KEY_SPACE:
            physics_.settings.paused ^= true;
            break;
        case GLFW_KEY_R:
            for (auto& o : scene_.objects)
                o.velocity = o.angularVelocity = glm::vec3(0);
            break;
        case GLFW_KEY_C:
            scene_.clearAll();
            break;
        case GLFW_KEY_DELETE:
        case GLFW_KEY_BACKSPACE: {
            SceneObject* sel = scene_.getSelected();
            if (sel) scene_.removeObject(sel->id);
            break;
        }
        case GLFW_KEY_D: {
            // Duplicate selected
            scene_.duplicateSelected();
            break;
        }
        case GLFW_KEY_F:
            // Focus camera on selected
            if (SceneObject* sel = scene_.getSelected())
                camera_.target = sel->position;
            break;
    }
}

// ---- Picking ----

int Application::pickObject(double mx, double my) {
    if (winW_ == 0 || winH_ == 0) return -1;

    glm::vec3 origin = camera_.position();
    glm::vec3 dir    = camera_.screenToRay((float)mx, (float)my,
                                            (float)winW_, (float)winH_);

    int   bestId   = -1;
    float bestDist = std::numeric_limits<float>::max();

    for (const auto& obj : scene_.objects) {
        // Ray-sphere test against bounding sphere
        float r    = obj.getBoundingRadius();
        glm::vec3 oc = origin - obj.position;
        float b   = glm::dot(oc, dir);
        float c   = glm::dot(oc, oc) - r * r;
        float disc= b*b - c;
        if (disc < 0) continue;
        float t = -b - std::sqrt(disc);
        if (t < 0) t = -b + std::sqrt(disc);
        if (t > 0 && t < bestDist) {
            bestDist = t;
            bestId   = obj.id;
        }
    }
    return bestId;
}

void Application::startDrag(int objId, double mx, double my) {
    SceneObject* obj = scene_.findById(objId);
    if (!obj || obj->isStatic) return;
    draggingObject_ = true;
    dragObjectId_   = objId;
    dragPlaneY_     = obj->position.y;
    // Pause object's velocity during drag
    obj->velocity        = {};
    obj->angularVelocity = {};
}

void Application::updateDrag(double mx, double my) {
    if (!draggingObject_) return;
    SceneObject* obj = scene_.findById(dragObjectId_);
    if (!obj) return;

    glm::vec3 origin = camera_.position();
    glm::vec3 dir    = camera_.screenToRay((float)mx, (float)my,
                                            (float)winW_, (float)winH_);

    // Intersect ray with horizontal plane at dragPlaneY_
    if (std::abs(dir.y) < 1e-6f) return;
    float t = (dragPlaneY_ - origin.y) / dir.y;
    if (t < 0) return;

    glm::vec3 newPos = origin + dir * t;
    newPos.y         = obj->position.y;
    obj->position    = newPos;
    obj->velocity    = {};
}

void Application::endDrag() {
    draggingObject_ = false;
    dragObjectId_   = -1;
}
