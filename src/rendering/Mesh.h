#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include <string>

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
};

struct MeshData {
    std::vector<Vertex>       vertices;
    std::vector<unsigned int> indices;
};

class Mesh {
public:
    ~Mesh();

    bool init(const MeshData& data);
    bool loadOBJ(const std::string& path);
    void draw() const;

    GLuint vao() const { return vao_; }
    int    indexCount() const { return (int)indexCount_; }

    // Primitive generators
    static MeshData makeSphere  (int rings = 20, int sectors = 20);
    static MeshData makeBox     ();
    static MeshData makeCylinder(int segments = 24);
    static MeshData makeCone    (int segments = 24);
    static MeshData makeCapsule (int segments = 24, int rings = 8);
    static MeshData makeGrid    (int halfSize = 50, float spacing = 1.0f);

private:
    GLuint vao_ = 0, vbo_ = 0, ebo_ = 0;
    GLsizei indexCount_ = 0;
    bool    wireframe_  = false;
};
