#pragma once

#include "display/text.hpp"
#include <string>

struct Game;
struct GLFWwindow;

class Display {
  public:
    explicit Display(GLFWwindow *window) : win(window) {}
    void render(Game &game);
    int width = 1280, height = 800;

  private:
    GLFWwindow *win;
    Renderer renderer;
    unsigned wallTexture = 0, floorTexture = 0;
    unsigned woodTexture = 0, redTexture = 0, rubberTexture = 0;
    TextRenderer text{renderer};
    bool mouseWas = false;
    bool draggingVolume = false;

    void drawWorld(const Game &game);
    void drawAvatar(const Game &game);
    void drawHud(Game &game);
    void drawSettings(Game &game, bool mouse, bool click);
    void cursorPosition(double &x, double &y) const;
    bool button(float x, float y, float w, float h, const std::wstring &label);
};
