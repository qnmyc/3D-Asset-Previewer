#include "Graphics.h"
#include <cmath>
#include <stdexcept>
#ifdef RASTER_PORTABLE
#include "EmbeddedShaders.h"
#else
#include <fstream>
#include <sstream>
#endif
#define STB_IMAGE_IMPLEMENTATION
#define STBI_WINDOWS_UTF8
#include <stb_image.h>

namespace lab {
static GLuint compile(GLenum type, const std::string &file) {
#ifdef RASTER_PORTABLE
    const char *ptr = embeddedShader(file);
#else
    std::ifstream input(std::string(RASTER_ROOT) + "/shaders/" + file);
    if (!input)
        throw std::runtime_error("Cannot open shader: " + file);
    std::stringstream stream;
    stream << input.rdbuf();
    std::string code = stream.str();
    const char *ptr = code.c_str();
#endif
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &ptr, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint n;
        glGetShaderiv(s, GL_INFO_LOG_LENGTH, &n);
        std::string log(n, ' ');
        glGetShaderInfoLog(s, n, nullptr, log.data());
        glDeleteShader(s);
        throw std::runtime_error(file + ": " + log);
    }
    return s;
}
static GLuint program(const std::vector<std::pair<GLenum, std::string>> &stages) {
    GLuint p = glCreateProgram();
    try {
        for (auto &[type, file] : stages) {
            GLuint s = compile(type, file);
            glAttachShader(p, s);
            glDeleteShader(s);
        }
        glLinkProgram(p);
        GLint ok;
        glGetProgramiv(p, GL_LINK_STATUS, &ok);
        if (!ok) {
            GLint n;
            glGetProgramiv(p, GL_INFO_LOG_LENGTH, &n);
            std::string log(n, ' ');
            glGetProgramInfoLog(p, n, nullptr, log.data());
            throw std::runtime_error(log);
        }
    } catch (...) {
        glDeleteProgram(p);
        throw;
    }
    return p;
}
Shader::Shader(const std::string &v, const std::string &f)
    : id(program({{GL_VERTEX_SHADER, v}, {GL_FRAGMENT_SHADER, f}})) {}
Shader::~Shader() {
    glDeleteProgram(id);
}
Texture::Texture() {
    glCreateTextures(GL_TEXTURE_2D, 1, &id);
}
Texture::~Texture() {
    glDeleteTextures(1, &id);
}
void Texture::allocate(int w, int h, GLenum f, int levels) {
    glTextureStorage2D(id, levels, f, w, h);
    glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, levels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(id, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}
void Texture::pixels(int w, int h, const unsigned char *data, bool srgb) {
    int levels = 1 + int(std::floor(std::log2(std::max(w, h))));
    allocate(w, h, srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, levels);
    glTextureSubImage2D(id, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateTextureMipmap(id);
    glTextureParameteri(id, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(id, GL_TEXTURE_WRAP_T, GL_REPEAT);
}
std::shared_ptr<Texture> Texture::file(const std::string &path, bool srgb) {
    int w, h, n;
    auto *p = stbi_load(path.c_str(), &w, &h, &n, 4);
    if (!p)
        throw std::runtime_error("Texture load failed: " + path);
    auto t = std::make_shared<Texture>();
    t->pixels(w, h, p, srgb);
    stbi_image_free(p);
    return t;
}
Mesh::Mesh(const std::vector<Vertex> &v, const std::vector<unsigned> &i) : count(GLsizei(i.size())) {
    glCreateVertexArrays(1, &vao);
    glCreateBuffers(1, &vbo);
    glCreateBuffers(1, &ebo);
    glNamedBufferStorage(vbo, v.size() * sizeof(Vertex), v.data(), 0);
    glNamedBufferStorage(ebo, i.size() * sizeof(unsigned), i.data(), 0);
    glVertexArrayVertexBuffer(vao, 0, vbo, 0, sizeof(Vertex));
    glVertexArrayElementBuffer(vao, ebo);
    const int sizes[] = {3, 3, 2, 4};
    const GLuint offsets[] = {offsetof(Vertex, position), offsetof(Vertex, normal), offsetof(Vertex, uv),
                              offsetof(Vertex, tangent)};
    for (GLuint a = 0; a < 4; a++) {
        glEnableVertexArrayAttrib(vao, a);
        glVertexArrayAttribFormat(vao, a, sizes[a], GL_FLOAT, GL_FALSE, offsets[a]);
        glVertexArrayAttribBinding(vao, a, 0);
    }
}
Mesh::~Mesh() {
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
}
void Mesh::draw() const {
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, nullptr);
}
std::shared_ptr<Mesh> Mesh::cube() {
    std::vector<Vertex> v;
    std::vector<unsigned> ids;
    const glm::vec3 normals[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (auto n : normals) {
        glm::vec3 t =
            glm::normalize(glm::cross(std::abs(n.y) > .9f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0), n));
        glm::vec3 b = glm::cross(n, t);
        unsigned o = unsigned(v.size());
        for (auto uv : {glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 1)})
            v.push_back({n + t * (uv.x * 2 - 1) + b * (uv.y * 2 - 1), n, uv, glm::vec4(t, 1)});
        ids.insert(ids.end(), {o, o + 1, o + 2, o, o + 2, o + 3});
    }
    return std::make_shared<Mesh>(v, ids);
}
} // namespace lab
