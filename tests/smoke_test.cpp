#include "checks.hpp"
#include "display/display.hpp"
#include "game/game.hpp"
#include <windows.h>
#include <GLFW/glfw3.h>
#include <array>
#include <fstream>
#include <iostream>
#include <vector>

namespace {
void screenshot(int w, int h, const char *path = "preview.bmp") {
    std::vector<unsigned char> pixels(size_t(w) * h * 4);
    glReadPixels(0, 0, w, h, GL_BGRA_EXT, GL_UNSIGNED_BYTE, pixels.data());
    BITMAPFILEHEADER f{};
    BITMAPINFOHEADER b{};
    f.bfType = 0x4d42;
    f.bfOffBits = sizeof(f) + sizeof(b);
    f.bfSize = f.bfOffBits + DWORD(pixels.size());
    b.biSize = sizeof(b);
    b.biWidth = w;
    b.biHeight = h;
    b.biPlanes = 1;
    b.biBitCount = 32;
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<char *>(&f), sizeof(f));
    out.write(reinterpret_cast<char *>(&b), sizeof(b));
    out.write(reinterpret_cast<char *>(pixels.data()), std::streamsize(pixels.size()));
}
using Pixel = std::array<unsigned char, 4>;

Pixel readHudCoordinate(int x, int y, int width, int height) {
    Pixel pixel{};
    glReadPixels(x * width / 1280, height - 1 - y * height / 800, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE,
                 pixel.data());
    return pixel;
}

} // namespace

static void stepSmokeTest(Game &g, int frames) {
    // Deterministic render coverage, without modifying saved records or injecting OS input.
    if (frames == 15 || frames == 153)
        g.settingsOpen = true;
    if (frames == 18 || frames == 157)
        g.settingsOpen = false;
    if (frames == 20)
        g.start();
    if (frames == 75)
        g.player.p = {0, .01f, -77.f}; // First checkpoint and its marker.
    if (frames == 90) {
        g.player = Player{};
        g.player.p = {0, .01f, -200.f};
        g.player.ground = true;
        g.player.v = {0, 0, -18};
    }
    if (frames >= 90 && frames < 120) {
        physics(g.player, g.map, {0, 0, -1}, true, 1.f / 60, g.walls, true);
        g.cameraHeight = .48f;
        g.cameraFov = 85;
        g.elapsed += 1. / 60;
    }
    if (frames == 120) {
        g.player = Player{};
        g.player.p = {4.f, 3.f, -368.f};
        g.player.v = {0, -1, -18};
        g.player.buffer = .13f;
        g.cameraHeight = 1;
    }
    if (frames >= 120 && frames < 150) {
        physics(g.player, g.map, {0, 0, -1}, true, 1.f / 60, g.walls);
        g.elapsed += 1. / 60;
    }
    if (frames == 150)
        g.state = State::Paused;
    if (frames == 165)
        g.start(true);
    if (frames == 160) {
        g.records = {64.5, 70.25};
        g.elapsed = 62.125;
        g.result = addFinishTime(g.records, g.elapsed);
        g.state = State::Finish;
    }
}

static bool checkSmokeFrame(int frames, int width, int height) {
    if (frames == 16 || frames == 154) {
        Pixel volumeBar = readHudCoordinate(148, 322, width, height);
        if (volumeBar[0] < volumeBar[1] + 50) {
            std::cerr << "Volume slider missing on frame " << frames << '\n';
            return false;
        }
    }
    if (frames == 10)
        screenshot(width, height, "preview-menu.bmp");
    if (frames == 102)
        screenshot(width, height, "preview-checkpoint.bmp");
    if (frames == 132)
        screenshot(width, height, "preview-side-tile.bmp");
    if (frames == 70)
        screenshot(width, height);
    GLenum err = glGetError();
    if (err == GL_NO_ERROR)
        return true;
    std::cerr << "GL error: " << err << '\n';
    return false;
}

int runSmokeTest(GLFWwindow *window) {
    Display display(window);
    Game game(window);
    for (int frame = 0; frame < 170; ++frame) {
        glfwPollEvents();
        if (glfwWindowShouldClose(window))
            return 1;
        stepSmokeTest(game, frame);
        display.render(game);
        if (!checkSmokeFrame(frame, display.width, display.height))
            return 1;
        glfwSwapBuffers(window);
    }
    return 0;
}
