#include "display/renderer.hpp"
#include <GL/glew.h>
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cstddef>
#include <cmath>
#include <algorithm>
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
        glm::vec3 corners[] = {n - u - v, n + u - v, n + u + v, n - u + v};
        glm::vec2 uvs[] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        for (int i = 0; i < 4; ++i) vertices.push_back({corners[i] * .5f, n, uvs[i]});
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
    if (!ownedTextures.empty()) glDeleteTextures(static_cast<GLsizei>(ownedTextures.size()), ownedTextures.data());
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
    glUniform1f(glGetUniformLocation(program, "specularStrength"), specularStrength);
    glUniform1f(glGetUniformLocation(program, "shininess"), shininess);
    const glm::vec3 accentEye = glm::vec3(view * glm::vec4(accentLightPosition, 1.f));
    glUniform3fv(glGetUniformLocation(program, "accentLightPosition"), 1, glm::value_ptr(accentEye));
    glUniform3fv(glGetUniformLocation(program, "accentLightColor"), 1, glm::value_ptr(accentLightColor));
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
void Renderer::box(const glm::mat4& parent, glm::vec3 position, glm::vec3 size, Color color,
                   unsigned texture, int texturedFace) {
    if (!texture || (texturedFace < 0 && texturedFace != -2) || texturedFace > 5) {
        solid(0, parent, position, size, color);
        return;
    }
    if (texturedFace == -2) {
        std::vector<Vertex> mapped = cubeVertices;
        for (int face = 0; face < 6; ++face) {
            const float u = face < 2 ? size.z : size.x;
            const float v = face < 2 ? size.y : face < 4 ? size.z : size.y;
            for (int i = face * 6; i < face * 6 + 6; ++i)
                mapped[i].uv *= glm::vec2(std::max(1.f, u / 2.f), std::max(1.f, v / 2.f));
        }
        draw(glm::scale(glm::translate(parent, position), size), mapped, {1, 1, 1}, 1, texture);
        return;
    }
    // The six cube faces each occupy six vertices. Draw the chosen face only once.
    std::vector<Vertex> plain, mapped;
    plain.reserve(30);
    mapped.reserve(6);
    for (int face = 0; face < 6; ++face) {
        const auto first = cubeVertices.begin() + face * 6;
        auto& target = face == texturedFace ? mapped : plain;
        target.insert(target.end(), first, first + 6);
    }
    glm::mat4 model = glm::scale(glm::translate(parent, position), size);
    draw(model, plain, color, 1, 0);
    draw(model, mapped, {1, 1, 1}, 1, texture);
}
unsigned Renderer::loadTexture(const wchar_t* path, bool repeat) {
    using Microsoft::WRL::ComPtr;
    HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(init) && init != RPC_E_CHANGED_MODE)
        throw std::runtime_error("COM initialization failed for texture loading");
    const bool uninitialize = SUCCEEDED(init);
    auto cleanup = [&] { if (uninitialize) CoUninitialize(); };
    try {
        ComPtr<IWICImagingFactory> factory;
        HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                      IID_PPV_ARGS(&factory));
        if (FAILED(hr)) throw std::runtime_error("WIC factory creation failed");
        ComPtr<IWICBitmapDecoder> decoder;
        hr = factory->CreateDecoderFromFilename(path, nullptr, GENERIC_READ,
                                                WICDecodeMetadataCacheOnLoad, &decoder);
        if (FAILED(hr)) throw std::runtime_error("Texture PNG not found or unreadable");
        ComPtr<IWICBitmapFrameDecode> frame;
        hr = decoder->GetFrame(0, &frame);
        if (FAILED(hr)) throw std::runtime_error("Texture PNG frame unavailable");
        ComPtr<IWICFormatConverter> converter;
        hr = factory->CreateFormatConverter(&converter);
        if (FAILED(hr)) throw std::runtime_error("WIC converter creation failed");
        hr = converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA,
                                   WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom);
        if (FAILED(hr)) throw std::runtime_error("Texture PNG conversion failed");
        UINT width = 0, height = 0;
        converter->GetSize(&width, &height);
        if (!width || !height) throw std::runtime_error("Texture PNG has empty dimensions");
        std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 4);
        hr = converter->CopyPixels(nullptr, width * 4, static_cast<UINT>(pixels.size()), pixels.data());
        if (FAILED(hr)) throw std::runtime_error("Texture PNG pixel copy failed");
        // WIC gives top-first rows; OpenGL UV (0,0) points to the bottom row.
        const size_t stride = static_cast<size_t>(width) * 4;
        for (UINT y = 0; y < height / 2; ++y)
            for (size_t x = 0; x < stride; ++x)
                std::swap(pixels[y * stride + x], pixels[(height - 1 - y) * stride + x]);
        GLuint id = 0;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        ownedTextures.push_back(id);
        cleanup();
        return id;
    } catch (...) {
        cleanup();
        throw;
    }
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
