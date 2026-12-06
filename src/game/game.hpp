#pragma once

#include "audio/sound.hpp"
#include "core/color.hpp"
#include "display/camera_settings.hpp"
#include "game/settings.hpp"
#include "game/controls.hpp"
#include "game/player.hpp"
#include "game/records.hpp"

enum class State { Menu, Playing, Paused, Finish };
struct Game {
    explicit Game(GLFWwindow *window) : controls(window) {}
    std::vector<Platform> map = makeMap();
    std::vector<Platform> walls = makeWalls(map);
    Player player;
    SoundSystem audio;
    Settings settings;
    bool settingsOpen = false, settingsSaveFailed = false;
    State state = State::Menu;
    std::vector<double> records;
    float yaw = 0, pitch = cameraSettings::initialPitchRadians, avatarYaw = 0;
    float cameraFov = cameraSettings::fieldOfViewDegrees, cameraHeight = 1.f;
    float avatarSquash = 0.f;
    double elapsed = 0, accumulator = 0;
    float stepPhase = 0;
    glm::vec3 handOffset[2]{glm::vec3(0.f), glm::vec3(0.f)}; // Left and right offsets in avatar space.
    bool saveOK = true;
    Color playerColor{.96f, .2f, .26f};

    bool practice = false;
    FinishResult result;
    std::wstring checkpointNotice;
    double noticeUntil = 0;
    void recover(ReturnReason reason);
    void start(bool practiceMap = false);
    void returnToMenu();
    void update(double dt);
    void advance(double dt, glm::vec3 wish, bool sprint, bool slide, bool grabHeld = false);

  private:
    Controls controls;
    glm::vec3 facingDirection{0, 0, -1};
    std::mt19937 colorRng{std::random_device{}()};
    void updateMovementFeedback(const Player &before, float tick);
    void updateWallHands(float dt);
    void updateFootsteps(const Player &before);
    void finish();
};
