#pragma once

#include "game/world.hpp"

constexpr float maxSpeed = 27.f;

struct Player {
    glm::vec3 p{0, .01f, 3.f}, v{0.f};
    bool ground = false, crouched = false, sliding = false, slideHeld = false, jumpArc = false;
    bool obstacleContact = false;
    float coyote = 0, buffer = 0, slideTime = 0, slideCooldown = 0, wallCooldown = 0;
    float wallFlash = 0;
    int checkpoint = 0, furthest = 0, falls = 0, wallId = -1, lastWall = -1;
    glm::vec3 wallNormal{0.f}, lastWallNormal{0.f};
    float grabHeldTime = 0;
    bool climbing = false, grabWasHeld = false, grabArmed = false;
    glm::vec3 ledgeTarget{0.f}, mantleDirection{0.f};
};

float horizontalSpeed(const Player &p);
void physics(Player &p, const std::vector<Platform> &map, glm::vec3 wish, bool sprint, float dt,
             const std::vector<Platform> &walls = {}, bool slide = false, glm::vec3 grabDirection = glm::vec3(0.f));
enum class ReturnReason { Fall, Manual };
void respawn(Player &p, const std::vector<Platform> &map, ReturnReason reason);
