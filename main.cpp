#include <GL/glew.h>
#include "display/display.hpp"
#include "game/game.hpp"
#include "game/records.hpp"
#include "tests/checks.hpp"
#include <GLFW/glfw3.h>
#include <iostream>
#include <string>

namespace {
int runGame(GLFWwindow *win) {
    Display display(win);
    Game game(win);
    game.records = readRecords();
    game.settings = loadSettings();
    game.audio.setVolume(game.settings.volume);
    if (!game.audio.enable())
        std::cerr << "Sound output unavailable.\n";
    Settings lastAttempt = game.settings;
    auto persistChanges = [&](bool retry) {
        if (!retry && game.settings.volume == lastAttempt.volume)
            return;
        lastAttempt = game.settings;
        game.settingsSaveFailed = !saveSettings(game.settings);
    };
    double last = glfwGetTime();
    while (!glfwWindowShouldClose(win)) {
        glfwPollEvents();
        double now = glfwGetTime();
        bool wasInSettings = game.settingsOpen;
        game.update(now - last);
        last = now;
        display.render(game);
        if (!game.settingsOpen || glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_RELEASE)
            persistChanges(wasInSettings && !game.settingsOpen && game.settingsSaveFailed);
        glfwSwapBuffers(win);
    }
    
    persistChanges(game.settingsSaveFailed);
    return 0;
}
} // namespace

int main(int argc, char **argv) {
    bool smoke = argc > 1 && std::string(argv[1]) == "--smoke-test";
    if (argc > 1 && std::string(argv[1]) == "--self-test")
        return runSelfTests();
    glfwSetErrorCallback([](int c, const char *s) { std::cerr << "GLFW " << c << ": " << s << '\n'; });
    if (!glfwInit())
        return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    GLFWwindow *win = glfwCreateWindow(1280, 800, "HomeRunBall | OpenGL Parkour", nullptr, nullptr);
    if (!win) {
        glfwTerminate();
        return 1;
    }
    glfwSetWindowSizeLimits(win, 960, 600, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwMakeContextCurrent(win);
    glewExperimental = GL_TRUE;
    const GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK) {
        std::cerr << "GLEW initialization failed: " << glewGetErrorString(glewStatus) << '\n';
        glfwDestroyWindow(win);
        glfwTerminate();
        return 1;
    }
    // Core Profile에서 GLEW 초기화가 남길 수 있는 오류 상태를 비운다.
    while (glGetError() != GL_NO_ERROR) {}
    glfwSwapInterval(1);
    std::cout << "OpenGL: " << glGetString(GL_VERSION) << '\n';
    glEnable(GL_MULTISAMPLE);
    int result = 1;
    try {
        result = smoke ? runSmokeTest(win) : runGame(win);
    } catch (const std::exception& error) {
        std::cerr << "Initialization or rendering failed: " << error.what() << '\n';
    }
    glfwDestroyWindow(win);
    glfwTerminate();
    return result;
}
