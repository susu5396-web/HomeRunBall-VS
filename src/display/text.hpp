#pragma once

#include "display/palette.hpp"
#include "display/renderer.hpp"
#include <map>
#include <string>
#include <utility>

class TextRenderer {
  public:
    explicit TextRenderer(Renderer& renderer) : renderer(renderer) {}
    ~TextRenderer();
    TextRenderer(const TextRenderer &) = delete;
    TextRenderer &operator=(const TextRenderer &) = delete;

    void draw(float x, float y, const std::wstring &str, int size = 18, Color c = ink);

  private:
    Renderer& renderer;
    struct Texture {
        unsigned int id;
        int w, h;
    };
    std::map<std::pair<std::wstring, int>, Texture> texts;
    static Texture makeText(const std::wstring &str, int size);
    void clear();
};
