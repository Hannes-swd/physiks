#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <rendering/Shader.h>
#include <rendering/Camera.h>
#include <rendering/Mesh.h>
#include <scene/SceneObject.h>
#include <vector>
#include <memory>
#include <unordered_map>
#include <string>
#include <functional>

struct RenderSettings {
    bool      showVectors    = true;
    bool      showShadows    = true;
    bool      showGrid       = true;
    bool      showTrajectory = true;
    glm::vec3 lightDir       = glm::normalize(glm::vec3(-0.5f, -1.0f, -0.3f));
    glm::vec3 lightColor     = {1.0f, 1.0f, 0.95f};
    float     ambientStrength= 0.25f;
};

class Renderer {
public:
    bool init(int width, int height);
    void shutdown();

    void render(const std::vector<SceneObject>& objects,
                const Camera& cam, int viewW, int viewH,
                const RenderSettings& rs,
                const glm::vec3& wind);

    void onResize(int w, int h);

    Mesh* getMesh(ShapeType shape, const std::string& customPath = "");

    int width()  const { return width_;  }
    int height() const { return height_; }

private:
    int width_ = 0, height_ = 0;

    Shader phongShader_, shadowShader_, arrowShader_, gridShader_;

    // Mesh cache keyed by (int)ShapeType
    std::unordered_map<int, std::unique_ptr<Mesh>> meshCache_;
    std::unique_ptr<Mesh> arrowMesh_;

    // Grid as raw line buffer (GL_LINES, not triangles)
    struct LineBuffer {
        GLuint  vao = 0, vbo = 0;
        GLsizei count = 0;
    };
    LineBuffer gridBuffer_;

    // Shadow map
    GLuint    shadowFBO_ = 0;
    GLuint    shadowMap_ = 0;
    int       shadowRes_ = 2048;
    glm::mat4 lightSpaceMatrix_ = glm::mat4(1.0f);

    void setupShadowFBO();
    void shadowPass(const std::vector<SceneObject>& objects, const glm::vec3& lightDir);
    void mainPass  (const std::vector<SceneObject>& objects,
                    const Camera& cam, int w, int h, const RenderSettings& rs);
    void drawArrow (const glm::vec3& origin, const glm::vec3& vec,
                    const glm::vec3& color,  const Camera& cam, int w, int h);
    void drawGrid  (const Camera& cam, int w, int h);
    void drawTrajectory(const SceneObject& obj, const Camera& cam, int w, int h);
    void drawWindArrows(const glm::vec3& wind, const Camera& cam, int w, int h);
};
