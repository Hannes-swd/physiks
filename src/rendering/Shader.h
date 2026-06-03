#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>

class Shader {
public:
    Shader() = default;
    bool load(const std::string& vertPath, const std::string& fragPath);
    void use() const;

    void setInt  (const std::string& name, int v)              const;
    void setFloat(const std::string& name, float v)            const;
    void setBool (const std::string& name, bool v)             const;
    void setVec3 (const std::string& name, const glm::vec3& v) const;
    void setMat4 (const std::string& name, const glm::mat4& v) const;

    GLuint id() const { return id_; }

private:
    GLuint id_ = 0;
    static std::string readFile(const std::string& path);
    static GLuint compileShader(GLenum type, const std::string& src);
};
