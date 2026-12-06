#include "display/display.hpp"
#include "game/game.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

void Display::drawAvatar(const Game &game) {
    Color c = game.playerColor;
    glm::mat4 pose = glm::translate(glm::mat4(1), game.player.p);
    pose = glm::rotate(pose, glm::radians(game.avatarYaw), glm::vec3(0, 1, 0));
    if (game.player.crouched) {
        pose = glm::translate(pose, glm::vec3(0, .07f, 0));
        pose = glm::scale(pose, glm::vec3(1.15f, .48f, 1.45f));
    } else {
        float rise = std::clamp(game.player.v.y / 16.3f, 0.f, 1.f);
        float stretch = rise * .12f;
        float horizontalScale = 1.f - stretch * .35f + game.avatarSquash * .55f;
        float verticalScale = 1.f + stretch - game.avatarSquash;
        pose = glm::scale(pose, glm::vec3(horizontalScale, verticalScale, horizontalScale));
        if (!game.player.ground)
            pose = glm::rotate(pose, glm::radians(-13.f), glm::vec3(1, 0, 0));
    }
    float walk = std::sin(glm::pi<float>() * game.stepPhase) * std::min(1.f, horizontalSpeed(game.player) / 5) * .1f;
    renderer.ball(pose, {0, .72f, 0}, {.4f, .49f, .32f}, c);
    renderer.ball(pose, {-.22f, .16f, walk}, {.18f, .14f, .26f}, ink);
    renderer.ball(pose, {.22f, .16f, -walk}, {.18f, .14f, .26f}, ink);
    renderer.ball(pose, glm::vec3{-.48f, .63f, -walk} + game.handOffset[0], {.14f, .18f, .15f}, c);
    renderer.ball(pose, glm::vec3{.48f, .63f, walk} + game.handOffset[1], {.14f, .18f, .15f}, c);
    renderer.ball(pose, {0, .85f, -.285f}, {.29f, .16f, .08f}, ink);
    renderer.ball(pose, {-.1f, .89f, -.354f}, {.045f, .045f, .02f}, {.8f, 1, 1});
    renderer.ball(pose, {.1f, .89f, -.354f}, {.045f, .045f, .02f}, {.8f, 1, 1});
}
