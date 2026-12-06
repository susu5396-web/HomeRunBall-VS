#pragma once
#include "core/color.hpp"
#include "core/vector.hpp"
#include <glm/mat4x4.hpp>
#include <vector>

struct Vertex {
    glm::vec3 position{0.f};
    glm::vec3 normal{0, 0, 1};
    glm::vec2 uv{0.f};
    glm::vec4 color{1};
};
class Renderer {
public:
    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    void camera(const glm::mat4& view, const glm::mat4& projection, bool fog);
    void box(const glm::mat4& parent, glm::vec3 position, glm::vec3 size, Color color,
             unsigned texture = 0, int texturedFace = -1);
    unsigned loadTexture(const wchar_t* path, bool repeat = false);
    void ball(const glm::mat4& parent, glm::vec3 position, glm::vec3 size, Color color);
    void triangles(const glm::mat4& model, const std::vector<Vertex>& vertices, Color color,
                   float alpha = 1, unsigned texture = 0);
    void rect(float x, float y, float w, float h, Color color, float alpha = 1, unsigned texture = 0);
    bool lighting = true;
    float specularStrength = 0.f, shininess = 32.f;
    glm::vec3 accentLightPosition{0.f};
    glm::vec3 accentLightColor{0.f};
private:
    unsigned program{}, vao{}, vbo{}, ebo{};
    std::vector<unsigned> ownedTextures;
    std::vector<Vertex> cubeVertices, sphereVertices;
    glm::mat4 view{1.f}, projection{1.f};
    void draw(const glm::mat4& model, const std::vector<Vertex>& vertices,
              Color color, float alpha, unsigned texture);
    void solid(unsigned geometry, const glm::mat4& parent, glm::vec3 position, glm::vec3 size, Color color);
};
