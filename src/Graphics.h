#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <memory>
#include <string>
#include <vector>

namespace lab {
std::string shaderPath(const std::string &name);
class Shader {
  public:
    GLuint id = 0;
    Shader(const std::string &vert, const std::string &frag);
    ~Shader();
    Shader(const Shader &) = delete;
    Shader &operator=(const Shader &) = delete;
    void use() const { glUseProgram(id); }
    void set(const char *n, int x) const { glUniform1i(glGetUniformLocation(id, n), x); }
    void set(const char *n, float x) const { glUniform1f(glGetUniformLocation(id, n), x); }
    void set(const char *n, glm::vec2 x) const {
        glUniform2fv(glGetUniformLocation(id, n), 1, glm::value_ptr(x));
    }
    void set(const char *n, glm::vec3 x) const {
        glUniform3fv(glGetUniformLocation(id, n), 1, glm::value_ptr(x));
    }
    void set(const char *n, glm::vec4 x) const {
        glUniform4fv(glGetUniformLocation(id, n), 1, glm::value_ptr(x));
    }
    void set(const char *n, const glm::mat4 &x) const {
        glUniformMatrix4fv(glGetUniformLocation(id, n), 1, GL_FALSE, glm::value_ptr(x));
    }
};
struct Texture {
    GLuint id = 0;
    Texture();
    ~Texture();
    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;
    void bind(int unit) const { glBindTextureUnit(unit, id); }
    void allocate(int w, int h, GLenum format, int levels = 1);
    void pixels(int w, int h, const unsigned char *rgba, bool srgb);
    static std::shared_ptr<Texture> file(const std::string &path, bool srgb);
};
struct Vertex {
    glm::vec3 position, normal;
    glm::vec2 uv;
    glm::vec4 tangent{1, 0, 0, 1};
};
class Mesh {
    GLuint vao = 0, vbo = 0, ebo = 0;
    GLsizei count = 0;

  public:
    Mesh(const std::vector<Vertex> &vertices, const std::vector<unsigned> &indices);
    ~Mesh();
    Mesh(const Mesh &) = delete;
    Mesh &operator=(const Mesh &) = delete;
    void draw() const;
    static std::shared_ptr<Mesh> cube();
};
} // namespace lab
