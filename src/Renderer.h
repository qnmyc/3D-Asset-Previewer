#pragma once
#include "Scene.h"

namespace lab {
struct Settings {
    int shadingMode = 0; // 0: PBR, 1: Toon (NPR)
    bool shadows = true;
    float lightScale = 1;
    glm::vec3 sunDirection = glm::normalize(glm::vec3(-.4f, 1, .6f));
    glm::vec3 sunColor{3, 2.8f, 2.5f};
};

// Two passes: depth from the light, then shaded geometry from the camera.
class Renderer {
    Shader surface{"surface.vert", "surface.frag"};
    Shader shadowShader{"shadow.vert", "shadow.frag"};
    GLuint shadowFBO = 0, shadowDepth = 0;
    static constexpr int shadowSize = 2048;

  public:
    Settings settings;
    Renderer();
    ~Renderer();
    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;
    void render(const Scene &scene, const Camera &camera, int width, int height);
};
} // namespace lab
