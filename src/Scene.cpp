#include "Scene.h"
#include <algorithm>
#include <assimp/Importer.hpp>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <filesystem>
#include <stb_image.h>
#include <stdexcept>
#include <unordered_map>

namespace lab {
static std::filesystem::path utf8Path(const std::string &text) {
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}
glm::vec3 Camera::front() const {
    float y = glm::radians(yaw), p = glm::radians(pitch);
    return glm::normalize(glm::vec3(std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)));
}
void Scene::load(const std::string &path) {
    stbi_set_flip_vertically_on_load(1); // Assimp uses bottom-left UVs; decoded image rows start at the top.
    // Assimp pretransforms static node hierarchy; skeletal animation is a later, separate importer path.
    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(
        path, aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace |
                  aiProcess_JoinIdenticalVertices | aiProcess_PreTransformVertices);
    if (!scene || !scene->HasMeshes())
        throw std::runtime_error(std::string("Model load failed: ") + importer.GetErrorString());
    std::vector<Object> result;
    std::unordered_map<std::string, std::shared_ptr<Texture>> cache;
    auto texture = [&](aiMaterial *mat, aiTextureType type, bool srgb) -> std::shared_ptr<Texture> {
        aiString file;
        if (mat->GetTexture(type, 0, &file) != AI_SUCCESS)
            return {};
        std::string key = file.C_Str();
        key += srgb ? "#s" : "#l";
        if (cache.contains(key))
            return cache[key];
        std::shared_ptr<Texture> t;
        if (auto *embedded = scene->GetEmbeddedTexture(file.C_Str())) {
            t = std::make_shared<Texture>();
            if (embedded->mHeight == 0) {
                int w, h, n;
                auto *p = stbi_load_from_memory(reinterpret_cast<const unsigned char *>(embedded->pcData),
                                                embedded->mWidth, &w, &h, &n, 4);
                if (!p)
                    throw std::runtime_error("Invalid embedded image");
                t->pixels(w, h, p, srgb);
                stbi_image_free(p);
            } else {
                std::vector<unsigned char> p(embedded->mWidth * embedded->mHeight * 4);
                for (size_t i = 0; i < p.size() / 4; i++) {
                    p[i * 4] = embedded->pcData[i].r;
                    p[i * 4 + 1] = embedded->pcData[i].g;
                    p[i * 4 + 2] = embedded->pcData[i].b;
                    p[i * 4 + 3] = embedded->pcData[i].a;
                }
                t->pixels(embedded->mWidth, embedded->mHeight, p.data(), srgb);
            }
        } else
        {
            auto texturePath = (utf8Path(path).parent_path() /
                                utf8Path(file.C_Str())).u8string();
            t = Texture::file(std::string(texturePath.begin(), texturePath.end()), srgb);
        }
        cache[key] = t;
        return t;
    };
    glm::vec3 lo(1e20f), hi(-1e20f);
    for (unsigned k = 0; k < scene->mNumMeshes; k++) {
        auto *m = scene->mMeshes[k];
        std::vector<Vertex> vertices;
        std::vector<unsigned> indices;
        for (unsigned i = 0; i < m->mNumVertices; i++) {
            auto p = m->mVertices[i], n = m->mNormals[i];
            Vertex v{{p.x, p.y, p.z}, {n.x, n.y, n.z}, {0, 0}};
            if (m->HasTextureCoords(0)) {
                auto uv = m->mTextureCoords[0][i];
                v.uv = {uv.x, uv.y};
            }
            if (m->HasTangentsAndBitangents()) {
                auto t = m->mTangents[i], b = m->mBitangents[i];
                v.tangent = {
                    t.x, t.y, t.z,
                    glm::dot(glm::cross(v.normal, glm::vec3(t.x, t.y, t.z)), glm::vec3(b.x, b.y, b.z)) < 0
                        ? -1.f
                        : 1.f};
            }
            lo = glm::min(lo, v.position);
            hi = glm::max(hi, v.position);
            vertices.push_back(v);
        }
        for (unsigned f = 0; f < m->mNumFaces; f++)
            if (m->mFaces[f].mNumIndices == 3)
                for (unsigned i = 0; i < 3; i++)
                    indices.push_back(m->mFaces[f].mIndices[i]);
        if (indices.empty())
            continue;
        Object o;
        o.mesh = std::make_shared<Mesh>(vertices, indices);
        auto *mat = scene->mMaterials[m->mMaterialIndex];
        aiColor4D color(1, 1, 1, 1);
        if (aiGetMaterialColor(mat, AI_MATKEY_BASE_COLOR, &color) != AI_SUCCESS)
            aiGetMaterialColor(mat, AI_MATKEY_COLOR_DIFFUSE, &color);
        o.material.color = {color.r, color.g, color.b, color.a};
        mat->Get(AI_MATKEY_METALLIC_FACTOR, o.material.metallic);
        mat->Get(AI_MATKEY_ROUGHNESS_FACTOR, o.material.roughness);
        aiColor3D emission(0, 0, 0);
        mat->Get(AI_MATKEY_COLOR_EMISSIVE, emission);
        o.material.emissive = {emission.r, emission.g, emission.b};
        o.material.base = texture(mat, aiTextureType_BASE_COLOR, true);
        if (!o.material.base)
            o.material.base = texture(mat, aiTextureType_DIFFUSE, true);
        o.material.normal = texture(mat, aiTextureType_NORMALS, false);
        o.material.metalRough = texture(mat, aiTextureType_METALNESS, false);
        o.material.occlusion = texture(mat, aiTextureType_AMBIENT_OCCLUSION, false);
        o.material.emission = texture(mat, aiTextureType_EMISSIVE, true);
        result.push_back(std::move(o));
    }
    if (result.empty())
        throw std::runtime_error("No triangle meshes in model");
    float extent = std::max({hi.x - lo.x, hi.y - lo.y, hi.z - lo.z, .001f});
    float scale = 6.f / extent;
    glm::vec3 center = (lo + hi) * .5f;
    glm::mat4 model = glm::scale(glm::mat4(1), glm::vec3(scale)) *
                      glm::translate(glm::mat4(1), -glm::vec3(center.x, lo.y, center.z));
    for (auto &o : result)
        o.transform = model;
    Object floor;
    floor.isGround = true;
    floor.mesh = Mesh::cube();
    floor.transform = glm::scale(glm::translate(glm::mat4(1), {0, -.3f, 0}), {10, .3f, 10});
    floor.material.color = {.2f, .25f, .3f, 1};
    result.insert(result.begin(), floor);
    objects = std::move(result);
    auto filename = utf8Path(path).filename().u8string();
    name.assign(filename.begin(), filename.end());
}
} // namespace lab
