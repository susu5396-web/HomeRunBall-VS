#include "display/renderer.hpp"
#include <GL/glew.h>
#include <windows.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cstddef>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <sstream>
#include <stdexcept>

namespace {
std::string readFile(const char* path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        // 실행 위치가 달라도 exe 옆에 복사된 셰이더를 찾는다.
        wchar_t module[MAX_PATH]{};
        GetModuleFileNameW(nullptr, module, MAX_PATH);
        file.open(std::filesystem::path(module).parent_path() / path, std::ios::binary);
    }
    if (!file) throw std::runtime_error(std::string("Shader file not found: ") + path);
    std::ostringstream stream; stream << file.rdbuf(); return stream.str();
}
GLuint compileShader(GLenum type, const char* path) {
    std::string source = readFile(path);
    const char* text = source.c_str();
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint ok; glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048]{}; glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error(std::string(path) + ": " + log);
    }
    return shader;
}
void upload(GLuint vao, GLuint vbo, GLuint ebo, const std::vector<Vertex>& vertices) {
    std::vector<unsigned> indices(vertices.size());
    for (unsigned i = 0; i < indices.size(); ++i) indices[i] = i;
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned), indices.data(), GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, uv)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, color)));
    glBindVertexArray(0);
}
} // namespace

Renderer::Renderer() {
    GLuint vs = compileShader(GL_VERTEX_SHADER, "shaders/vertex.glsl");
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, "shaders/fragment.glsl");
    program = glCreateProgram();
    glAttachShader(program, vs); glAttachShader(program, fs); glLinkProgram(program);
    glDeleteShader(vs); glDeleteShader(fs);
    GLint ok; glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048]{}; glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        throw std::runtime_error(std::string("Shader link: ") + log);
    }
    glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo); glGenBuffers(1, &ebo);
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;
    for (glm::vec3 n : {glm::vec3(1, 0, 0), glm::vec3(-1, 0, 0), glm::vec3(0, 1, 0), glm::vec3(0, -1, 0),
                        glm::vec3(0, 0, 1), glm::vec3(0, 0, -1)}) {
        glm::vec3 u = n.y == 0 ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
        glm::vec3 v = glm::cross(n, u);
        unsigned first = static_cast<unsigned>(vertices.size());
        for (glm::vec3 point : {n - u - v, n + u - v, n + u + v, n - u + v}) vertices.push_back({point * .5f, n});
        for (unsigned offset : {0, 1, 2, 0, 2, 3}) indices.push_back(first + offset);
    }
    for (unsigned i : indices) cubeVertices.push_back(vertices[i]);
    vertices.clear(); indices.clear();
    for (int j = 0; j <= 12; ++j) {
        float pitch = -glm::pi<float>() / 2 + glm::pi<float>() * j / 12;
        for (int i = 0; i <= 20; ++i) {
            float yaw = 2 * glm::pi<float>() * i / 20;
            glm::vec3 n{std::cos(pitch) * std::cos(yaw), std::sin(pitch), std::cos(pitch) * std::sin(yaw)};
            vertices.push_back({n, n});
            if (j < 12 && i < 20) {
                unsigned a = j * 21 + i;
                indices.insert(indices.end(), {a, a + 21, a + 1, a + 1, a + 21, a + 22});
            }
        }
    }
    for (unsigned i : indices) sphereVertices.push_back(vertices[i]);
}
Renderer::~Renderer() {
    glDeleteBuffers(1, &ebo); glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao); glDeleteProgram(program);
}
void Renderer::camera(const glm::mat4& newView, const glm::mat4& newProjection, bool fog) {
    view = newView; projection = newProjection; lighting = fog;
}
void Renderer::draw(const glm::mat4& model, const std::vector<Vertex>& vertices,
                    Color color, float alpha, unsigned texture) {
    if (vertices.empty()) return;
    // 도형의 정점과 인덱스를 버퍼에 올려 Core Profile 방식으로 그린다.
    upload(vao, vbo, ebo, vertices);
    glUseProgram(program);
    glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniform4f(glGetUniformLocation(program, "tint"), color.r, color.g, color.b, alpha);
    glUniform1i(glGetUniformLocation(program, "lightingEnabled"), lighting ? 1 : 0);
    const glm::vec3 eyeLight = glm::vec3(view * glm::vec4(-30.f, 55.f, 25.f, 0.f));
    glUniform3fv(glGetUniformLocation(program, "lightDirection"), 1, glm::value_ptr(eyeLight));
    glUniform1i(glGetUniformLocation(program, "textured"), texture ? 1 : 0);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(glGetUniformLocation(program, "imageTexture"), 0);
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(vertices.size()), GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
void Renderer::solid(unsigned geometry, const glm::mat4& parent, glm::vec3 position,
                     glm::vec3 size, Color color) {
    draw(glm::scale(glm::translate(parent, position), size),
         geometry == 0 ? cubeVertices : sphereVertices, color, 1, 0);
}
void Renderer::box(const glm::mat4& parent, glm::vec3 position, glm::vec3 size, Color color) {
    solid(0, parent, position, size, color);
}
void Renderer::ball(const glm::mat4& parent, glm::vec3 position, glm::vec3 size, Color color) {
    solid(1, parent, position, size, color);
}
void Renderer::triangles(const glm::mat4& model, const std::vector<Vertex>& vertices, Color color,
                         float alpha, unsigned texture) { draw(model, vertices, color, alpha, texture); }
void Renderer::rect(float x, float y, float w, float h, Color color, float alpha, unsigned texture) {
    Vertex a{{x, y, 0}}, b{{x + w, y, 0}}, c{{x + w, y + h, 0}}, d{{x, y + h, 0}};
    b.uv = {1, 0}; c.uv = {1, 1}; d.uv = {0, 1};
    triangles(glm::mat4(1), {a, b, c, a, c, d}, color, alpha, texture);
}
