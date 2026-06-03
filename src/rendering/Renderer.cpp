#include "Renderer.h"
#include <functional>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <cmath>

using namespace glm;

// ----------------------------------------------------------------

bool Renderer::init(int width, int height) {
    width_ = width; height_ = height;

    if (!phongShader_.load("shaders/phong.vert",  "shaders/phong.frag"))  return false;
    if (!shadowShader_.load("shaders/shadow.vert", "shaders/shadow.frag")) return false;
    if (!arrowShader_.load("shaders/arrow.vert",  "shaders/arrow.frag"))  return false;
    if (!gridShader_.load("shaders/grid.vert",   "shaders/grid.frag"))   return false;

    setupShadowFBO();

    // Build primitive mesh cache
    struct Entry { ShapeType t; std::function<MeshData()> fn; };
    std::vector<Entry> entries = {
        {ShapeType::Sphere,   []{ return Mesh::makeSphere(); }},
        {ShapeType::Box,      []{ return Mesh::makeBox(); }},
        {ShapeType::Cylinder, []{ return Mesh::makeCylinder(); }},
        {ShapeType::Cone,     []{ return Mesh::makeCone(); }},
        {ShapeType::Capsule,  []{ return Mesh::makeCapsule(); }},
    };
    for (auto& e : entries) {
        auto m = std::make_unique<Mesh>();
        m->init(e.fn());
        meshCache_[(int)e.t] = std::move(m);
    }

    // Arrow mesh (thin cylinder, drawn as shaft)
    arrowMesh_ = std::make_unique<Mesh>();
    arrowMesh_->init(Mesh::makeCylinder(12));

    // Grid as GL_LINES buffer
    {
        MeshData gd = Mesh::makeGrid(60, 1.0f);
        glGenVertexArrays(1, &gridBuffer_.vao);
        glGenBuffers(1, &gridBuffer_.vbo);
        glBindVertexArray(gridBuffer_.vao);
        glBindBuffer(GL_ARRAY_BUFFER, gridBuffer_.vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     gd.vertices.size() * sizeof(Vertex),
                     gd.vertices.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glBindVertexArray(0);
        gridBuffer_.count = (GLsizei)gd.vertices.size();
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(1.2f);

    return true;
}

void Renderer::setupShadowFBO() {
    if (shadowFBO_) { glDeleteFramebuffers(1,&shadowFBO_); glDeleteTextures(1,&shadowMap_); }

    glGenFramebuffers(1, &shadowFBO_);
    glGenTextures(1, &shadowMap_);
    glBindTexture(GL_TEXTURE_2D, shadowMap_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT,
                 shadowRes_, shadowRes_, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border[] = {1,1,1,1};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                           GL_TEXTURE_2D, shadowMap_, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::shutdown() {
    glDeleteFramebuffers(1, &shadowFBO_);
    glDeleteTextures(1, &shadowMap_);
    if (gridBuffer_.vao) { glDeleteVertexArrays(1,&gridBuffer_.vao); glDeleteBuffers(1,&gridBuffer_.vbo); }
}

void Renderer::onResize(int w, int h) {
    width_ = w; height_ = h;
    glViewport(0, 0, w, h);
}

Mesh* Renderer::getMesh(ShapeType shape, const std::string& customPath) {
    if (shape == ShapeType::CustomMesh) {
        if (!customPath.empty()) {
            auto m = std::make_unique<Mesh>();
            if (m->loadOBJ(customPath)) {
                Mesh* ptr = m.get();
                meshCache_[(int)ShapeType::CustomMesh] = std::move(m);
                return ptr;
            }
        }
        return meshCache_[(int)ShapeType::Box].get();
    }
    auto it = meshCache_.find((int)shape);
    return it != meshCache_.end() ? it->second.get() : nullptr;
}

// ---- Shadow pass ----

void Renderer::shadowPass(const std::vector<SceneObject>& objects, const vec3& lightDir) {
    vec3 ld = normalize(lightDir);
    mat4 lightView = lookAt(-ld * 60.0f, vec3(0,0,0), vec3(0,1,0));
    mat4 lightProj = ortho(-50.f,50.f,-50.f,50.f, 1.0f, 200.f);
    lightSpaceMatrix_ = lightProj * lightView;

    glViewport(0, 0, shadowRes_, shadowRes_);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO_);
    glClear(GL_DEPTH_BUFFER_BIT);

    shadowShader_.use();
    shadowShader_.setMat4("lightSpaceMatrix", lightSpaceMatrix_);

    glCullFace(GL_FRONT);
    for (const auto& obj : objects) {
        Mesh* m = getMesh(obj.shape, obj.meshPath);
        if (!m) continue;
        shadowShader_.setMat4("model", obj.getModelMatrix());
        m->draw();
    }
    glCullFace(GL_BACK);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// ---- Main pass ----

void Renderer::mainPass(const std::vector<SceneObject>& objects,
                         const Camera& cam, int w, int h,
                         const RenderSettings& rs)
{
    glViewport(0, 0, w, h);
    glClearColor(0.12f, 0.13f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float aspect = (h > 0) ? (float)w / (float)h : 1.0f;
    mat4 view = cam.view();
    mat4 proj = cam.projection(aspect);

    phongShader_.use();
    phongShader_.setMat4("view",  view);
    phongShader_.setMat4("projection", proj);
    phongShader_.setMat4("lightSpaceMatrix", lightSpaceMatrix_);
    phongShader_.setVec3("lightDir",        rs.lightDir);
    phongShader_.setVec3("lightColor",      rs.lightColor);
    phongShader_.setVec3("viewPos",         cam.position());
    phongShader_.setFloat("ambientStrength", rs.ambientStrength);
    phongShader_.setInt("shadowMap", 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, shadowMap_);

    for (const auto& obj : objects) {
        Mesh* m = getMesh(obj.shape, obj.meshPath);
        if (!m) continue;
        phongShader_.setMat4("model", obj.getModelMatrix());
        phongShader_.setVec3("objectColor", obj.material.color);
        phongShader_.setBool("selected", obj.selected);
        m->draw();
    }
}

// ---- Arrow ----

static mat4 buildArrowMatrix(const vec3& origin, const vec3& v) {
    float len = length(v);
    if (len < 1e-6f) return mat4(1.0f);

    vec3 dir  = v / len;
    vec3 tmpUp= (std::abs(dir.y) > 0.99f) ? vec3(1,0,0) : vec3(0,1,0);
    vec3 rgt  = normalize(cross(dir, tmpUp));
    vec3 up   = cross(rgt, dir);

    mat4 rot(1.0f);
    rot[0] = vec4(rgt, 0);
    rot[1] = vec4(dir, 0);
    rot[2] = vec4(up,  0);

    mat4 T = translate(mat4(1.0f), origin + dir * (len * 0.5f));
    mat4 S = scale(mat4(1.0f), vec3(0.06f, len, 0.06f));
    return T * rot * S;
}

void Renderer::drawArrow(const vec3& origin, const vec3& v,
                          const vec3& color,
                          const Camera& cam, int w, int h)
{
    if (length(v) < 1e-5f || !arrowMesh_) return;
    float aspect = (h > 0) ? (float)w / h : 1.0f;

    arrowShader_.use();
    arrowShader_.setVec3("arrowColor", color);
    arrowShader_.setMat4("mvp", cam.projection(aspect) * cam.view() * buildArrowMatrix(origin, v));
    arrowMesh_->draw();
}

void Renderer::drawGrid(const Camera& cam, int w, int h) {
    if (!gridBuffer_.vao) return;
    float aspect = (h > 0) ? (float)w / h : 1.0f;

    gridShader_.use();
    gridShader_.setMat4("view",       cam.view());
    gridShader_.setMat4("projection", cam.projection(aspect));

    glBindVertexArray(gridBuffer_.vao);
    glDrawArrays(GL_LINES, 0, gridBuffer_.count);
    glBindVertexArray(0);
}

void Renderer::drawTrajectory(const SceneObject& obj,
                               const Camera& cam, int w, int h)
{
    if (obj.trajectory.size() < 2) return;
    float aspect = (h > 0) ? (float)w / h : 1.0f;
    mat4 vp = cam.projection(aspect) * cam.view();

    GLuint tvao, tvbo;
    glGenVertexArrays(1, &tvao);
    glGenBuffers(1, &tvbo);
    glBindVertexArray(tvao);
    glBindBuffer(GL_ARRAY_BUFFER, tvbo);
    glBufferData(GL_ARRAY_BUFFER,
                 obj.trajectory.size() * sizeof(vec3),
                 obj.trajectory.data(), GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), nullptr);

    arrowShader_.use();
    arrowShader_.setVec3("arrowColor", {1.0f, 0.85f, 0.1f});
    arrowShader_.setMat4("mvp", vp);
    glDrawArrays(GL_LINE_STRIP, 0, (GLsizei)obj.trajectory.size());

    glBindVertexArray(0);
    glDeleteBuffers(1, &tvbo);
    glDeleteVertexArrays(1, &tvao);
}

void Renderer::drawWindArrows(const vec3& wind,
                               const Camera& cam, int w, int h)
{
    if (length(wind) < 0.1f) return;
    for (int xi = -3; xi <= 3; xi += 2)
        for (int zi = -3; zi <= 3; zi += 2)
            drawArrow({(float)xi * 6, 2.0f, (float)zi * 6},
                      wind * 0.3f, {0.3f, 0.7f, 1.0f}, cam, w, h);
}

// ---- Public render entry ----

void Renderer::render(const std::vector<SceneObject>& objects,
                       const Camera& cam, int viewW, int viewH,
                       const RenderSettings& rs,
                       const vec3& wind)
{
    if (rs.showShadows)
        shadowPass(objects, rs.lightDir);

    mainPass(objects, cam, viewW, viewH, rs);

    if (rs.showGrid)
        drawGrid(cam, viewW, viewH);

    if (rs.showVectors) {
        drawWindArrows(wind, cam, viewW, viewH);
        for (const auto& obj : objects) {
            if (!obj.showVectors) continue;
            drawArrow(obj.position, obj.velocity * 0.25f,
                      {0.2f, 1.0f, 0.2f}, cam, viewW, viewH);
            drawArrow(obj.position, vec3(0,-1,0) * 1.8f,
                      {1.0f, 0.3f, 0.3f}, cam, viewW, viewH);
        }
    }

    if (rs.showTrajectory)
        for (const auto& obj : objects)
            drawTrajectory(obj, cam, viewW, viewH);
}
