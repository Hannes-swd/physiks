#include "Shader.h"
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <iostream>

std::string Shader::readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) {
        std::cerr << "[Shader] Cannot open: " << path << "\n";
        return "";
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

GLuint Shader::compileShader(GLenum type, const std::string& src) {
    GLuint s = glCreateShader(type);
    const char* c = src.c_str();
    glShaderSource(s, 1, &c, nullptr);
    glCompileShader(s);

    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        std::cerr << "[Shader] Compile error ("
                  << (type == GL_VERTEX_SHADER ? "vert" : "frag")
                  << "): " << log << "\n";
        glDeleteShader(s);
        return 0;
    }
    return s;
}

bool Shader::load(const std::string& vertPath, const std::string& fragPath) {
    std::string vSrc = readFile(vertPath);
    std::string fSrc = readFile(fragPath);
    if (vSrc.empty() || fSrc.empty()) return false;

    GLuint vert = compileShader(GL_VERTEX_SHADER,   vSrc);
    GLuint frag = compileShader(GL_FRAGMENT_SHADER, fSrc);
    if (!vert || !frag) { glDeleteShader(vert); glDeleteShader(frag); return false; }

    if (id_) glDeleteProgram(id_);
    id_ = glCreateProgram();
    glAttachShader(id_, vert);
    glAttachShader(id_, frag);
    glLinkProgram(id_);

    GLint ok;
    glGetProgramiv(id_, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(id_, sizeof(log), nullptr, log);
        std::cerr << "[Shader] Link error: " << log << "\n";
        glDeleteProgram(id_); id_ = 0;
    }

    glDeleteShader(vert);
    glDeleteShader(frag);
    return id_ != 0;
}

void Shader::use() const { glUseProgram(id_); }

void Shader::setInt  (const std::string& n, int v)           const { glUniform1i(glGetUniformLocation(id_, n.c_str()), v); }
void Shader::setFloat(const std::string& n, float v)         const { glUniform1f(glGetUniformLocation(id_, n.c_str()), v); }
void Shader::setBool (const std::string& n, bool v)          const { glUniform1i(glGetUniformLocation(id_, n.c_str()), (int)v); }
void Shader::setVec3 (const std::string& n, const glm::vec3& v) const { glUniform3fv(glGetUniformLocation(id_, n.c_str()), 1, glm::value_ptr(v)); }
void Shader::setMat4 (const std::string& n, const glm::mat4& v) const { glUniformMatrix4fv(glGetUniformLocation(id_, n.c_str()), 1, GL_FALSE, glm::value_ptr(v)); }
