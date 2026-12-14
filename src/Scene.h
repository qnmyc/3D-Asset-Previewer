#pragma once
#include "Graphics.h"
#include <glm/gtc/matrix_transform.hpp>

namespace lab {
struct Material {
    glm::vec4 color{1};
    glm::vec3 emissive{0};
    float metallic = 0, roughness = .5f;
    std::shared_ptr<Texture> base, normal, metalRough, occlusion, emission;
};
struct Object {
    std::shared_ptr<Mesh> mesh;
    Material material;
    glm::mat4 transform{1};
    bool isGround = false;
};
struct Camera {
    glm::vec3 position{9, 6, 12};
    float yaw = -127, pitch = -18, fov = 50;
    glm::vec3 front() const;
    glm::mat4 view() const { return glm::lookAt(position, position + front(), glm::vec3(0, 1, 0)); }
};
class Scene {
  public:
    std::vector<Object> objects;
    std::string name;
    void load(const std::string &path);
};
} // namespace lab
