#include "display/display.hpp"
#include "game/game.hpp"
#include <GLFW/glfw3.h>

void Display::render(Game &game) {
    glfwGetFramebufferSize(win, &width, &height);
    if (width <= 0 || height <= 0)
        return;
    glViewport(0, 0, width, height);
    glClearColor(.80f, .89f, .96f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawWorld(game);
    drawHud(game);
}
