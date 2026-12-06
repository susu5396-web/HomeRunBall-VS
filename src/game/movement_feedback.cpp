#include "game/game.hpp"
#include <algorithm>
#include <glm/vec2.hpp>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

void Game::updateFootsteps(const Player &before) {
    if (!before.ground || !player.ground || player.sliding || player.climbing) {
        stepPhase = 0;
        return;
    }
    // Measure resolved displacement so pushing into a wall never produces steps.
    float distance = glm::distance(glm::vec2(player.p.x, player.p.z), glm::vec2(before.p.x, before.p.z));
    float speed = horizontalSpeed(player);
    if (distance < .0001f || speed < .3f) {
        stepPhase = 0;
        return;
    }
    float stepLength = 1.65f + .095f * speed;
    float nextPhase = stepPhase + distance / stepLength;
    if (int(nextPhase + .5f) != int(stepPhase + .5f))
        audio.play(speed > 10.f ? Sound::RunStep : Sound::WalkStep);
    stepPhase = std::fmod(nextPhase, 2.f);
}

void Game::updateWallHands(float dt) {
    glm::vec3 offsets[2]{glm::vec3(0.f), glm::vec3(0.f)};
    if (player.wallId >= 0 && !player.ground && !player.climbing && !player.crouched) {
        const int id = player.wallId;
        const auto &wall = id < int(walls.size()) ? walls[id] : map[id - int(walls.size())];
        const glm::vec3 normal = player.wallNormal;
        const glm::mat4 heading = glm::rotate(glm::mat4(1.f), glm::radians(avatarYaw), glm::vec3(0, 1, 0));
        const glm::vec3 right = glm::vec3(heading[0]);
        int hand = glm::dot(normal, right) > 0 ? 0 : 1;
        float side = hand == 0 ? -1.f : 1.f;
        glm::vec3 palm = right * (.36f * side);
        // Project the raised palm onto the contacted face; its surface touches the wall.
        float halfExtent = .5f * (std::abs(normal.x) * wall.s.x + std::abs(normal.z) * wall.s.z);
        palm = palm + normal * (halfExtent + .14f - glm::dot(player.p + palm - wall.p, normal));
        // Convert the contact offset from world axes to the airborne avatar's local axes.
        const glm::mat3 pose(glm::rotate(heading, glm::radians(-13.f), glm::vec3(1, 0, 0)));
        const glm::vec3 target = glm::transpose(pose) * glm::vec3(palm.x, 1.19f, palm.z);
        offsets[hand] = target - glm::vec3{.48f * side, .63f, 0};
    }
    float blend = -std::expm1(-20.f * dt);
    for (int hand = 0; hand < 2; ++hand)
        handOffset[hand] = handOffset[hand] + (offsets[hand] - handOffset[hand]) * blend;
}

void Game::updateMovementFeedback(const Player &before, float tick) {
    if (before.ground && !player.ground && player.v.y > 0)
        avatarSquash = .15f;
    else if (!before.ground && player.ground)
        avatarSquash = std::clamp(-before.v.y * .016f, 0.f, .24f);
    else
        avatarSquash *= std::exp(-12.f * tick);
    if (player.wallFlash > before.wallFlash)
        audio.play(Sound::WallKick);
    else if (before.buffer > 0 && player.buffer == 0 && !player.ground && player.v.y > 0 && player.v.y > before.v.y)
        audio.play(Sound::Jump);
    if (player.sliding && !before.sliding)
        audio.play(Sound::Slide);
    else if (before.sliding && !player.sliding)
        audio.stop(Sound::Slide);
    updateWallHands(tick);
    updateFootsteps(before);
    if (player.climbing && !before.climbing)
        audio.play(Sound::Climb);
    if (player.ground && !before.ground && before.v.y < -1.5f)
        audio.play(Sound::Land);
}
