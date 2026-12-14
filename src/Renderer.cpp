#include "Renderer.h"
#include <cmath>
#include <stdexcept>

namespace lab {
Renderer::Renderer() {
    // Shadow mapping needs a depth texture, not a color image.
    glCreateFramebuffers(1, &shadowFBO);
    glCreateTextures(GL_TEXTURE_2D, 1, &shadowDepth);
    glTextureStorage2D(shadowDepth, 1, GL_DEPTH_COMPONENT32F, shadowSize, shadowSize);
    glTextureParameteri(shadowDepth, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTextureParameteri(shadowDepth, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTextureParameteri(shadowDepth, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTextureParameteri(shadowDepth, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border[] = {1, 1, 1, 1};
    glTextureParameterfv(shadowDepth, GL_TEXTURE_BORDER_COLOR, border);
    glNamedFramebufferTexture(shadowFBO, GL_DEPTH_ATTACHMENT, shadowDepth, 0);
    glNamedFramebufferDrawBuffer(shadowFBO, GL_NONE);
    glNamedFramebufferReadBuffer(shadowFBO, GL_NONE);
    if (glCheckNamedFramebufferStatus(shadowFBO, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        glDeleteFramebuffers(1, &shadowFBO);
        glDeleteTextures(1, &shadowDepth);
        throw std::runtime_error("Shadow framebuffer incomplete");
    }
}
Renderer::~Renderer() {
    glDeleteFramebuffers(1, &shadowFBO);
    glDeleteTextures(1, &shadowDepth);
}
void Renderer::render(const Scene &scene, const Camera &camera, int width, int height) {
    if (width <= 0 || height <= 0) return;
    const auto &s = settings;
    glm::vec3 sun = glm::normalize(s.sunDirection);
    glm::vec3 up = std::abs(sun.y) > .99f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
    glm::mat4 lightVP = glm::ortho(-14.f, 14.f, -14.f, 14.f, .1f, 50.f) *
                        glm::lookAt(sun * 22.f, glm::vec3(0), up);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FRAMEBUFFER_SRGB); // surface.frag converts linear colors to sRGB once.

    // 1. Draw from the light: store the nearest surface at each shadow texel.
    if (s.shadows) {
        glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
        glViewport(0, 0, shadowSize, shadowSize);
        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(2, 4);
        shadowShader.use();
        shadowShader.set("lightVP", lightVP);
        for (const auto &object : scene.objects) {
            shadowShader.set("model", object.transform);
            object.mesh->draw();
        }
        glDisable(GL_POLYGON_OFFSET_FILL);
    }

    // 2. Draw from the camera: read the model's materials and shade into the window.
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);
    glClearColor(.08f, .10f, .14f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glm::mat4 projection = glm::perspective(glm::radians(camera.fov),
                                            float(width) / height, .1f, 100.f);
    surface.use();
    const glm::mat4 viewProjection = projection * camera.view();
    surface.set("viewProjection", viewProjection);
    surface.set("lightVP", lightVP);
    surface.set("cameraPosition", camera.position);
    surface.set("sunDirection", sun);
    surface.set("sunColor", s.sunColor * s.lightScale);
    surface.set("shadingMode", s.shadingMode);
    surface.set("enableShadow", int(s.shadows));
    glBindTextureUnit(5, shadowDepth);
    for (const auto &object : scene.objects) {
        const auto &m = object.material;
        surface.set("isGround", int(object.isGround));
        surface.set("model", object.transform);
        surface.set("baseColor", m.color);
        surface.set("metallic", m.metallic);
        surface.set("roughness", m.roughness);
        surface.set("emissive", m.emissive);
        const std::shared_ptr<Texture> textures[] = {m.base, m.normal, m.metalRough, m.occlusion, m.emission};
        const char *flags[] = {"hasBase", "hasNormal", "hasMetalRough", "hasAO", "hasEmission"};
        for (int i = 0; i < 5; ++i) {
            surface.set(flags[i], textures[i] ? 1 : 0);
            glBindTextureUnit(i, textures[i] ? textures[i]->id : 0);
        }
        object.mesh->draw();
    }

    // Depth from the shaded model hides the interior of the expanded back faces.
    if (s.shadingMode == 1) {
        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);
        glDepthMask(GL_FALSE);
        outline.use();
        outline.set("viewProjection", viewProjection);
        outline.set("viewport", glm::vec2(width, height));
        for (const auto &object : scene.objects) {
            if (object.isGround) continue;
            outline.set("model", object.transform);
            object.mesh->draw();
        }
        glDepthMask(GL_TRUE);
        glCullFace(GL_BACK);
        glDisable(GL_CULL_FACE);
    }
}
} // namespace lab
