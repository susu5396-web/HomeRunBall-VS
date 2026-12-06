#include "game/game.hpp"
#include "game/records.hpp"
#include <algorithm>
#include <glm/trigonometric.hpp>

void Game::start(bool practiceMap) {
    practice = practiceMap;
    map = practice ? makePracticeFloor() : makeMap();
    walls = practice ? makePracticeObstacles() : makeWalls(map);
    if (!practice) {
        auto obstacleSolids = makeCourseObstacleColliders(0.f);
        walls.insert(walls.end(), obstacleSolids.begin(), obstacleSolids.end());
    }
    audio.stop(Sound::Slide);
    stepPhase = 0;
    handOffset[0] = handOffset[1] = glm::vec3(0.f);
    player = Player{};
    if (practice)
        player.p.z = map.front().p.z + 4;
    else
        player.p = {map.front().p.x, top(map.front()) + .01f,
                    map.front().p.z + std::min(3.f, map.front().s.z / 2 - 1.f)};
    playerColor = vividColor(colorRng);
    elapsed = accumulator = noticeUntil = 0;
    checkpointNotice.clear();
    result = {};
    yaw = avatarYaw = 0;
    facingDirection = {0, 0, -1};
    pitch = cameraSettings::initialPitchRadians;
    cameraFov = cameraSettings::fieldOfViewDegrees;
    cameraHeight = 1.f;
    avatarSquash = 0.f;
    state = State::Playing;
    controls.capture(true);
}
void Game::finish() {
    state = State::Finish;
    audio.stop(Sound::Slide);
    audio.play(Sound::Finish);
    controls.capture(false);
    result = addFinishTime(records, elapsed);
    saveOK = saveRecords(records);
}
void Game::recover(ReturnReason reason) {
    audio.stop(Sound::Slide);
    stepPhase = 0;
    avatarSquash = 0.f;
    respawn(player, map, reason);
    handOffset[0] = handOffset[1] = glm::vec3(0.f);
    audio.play(Sound::Recover);
    checkpointNotice = player.checkpoint == 0 ? L"출발 지점 복귀" : L"체크포인트 복귀";
    noticeUntil = elapsed + 1.6;
}

void Game::update(double dt) {
    const Actions input = controls.actions();
    if (settingsOpen) {
        if (input.escape)
            settingsOpen = false;
        return;
    }
    if (input.changeColor)
        playerColor = vividColor(colorRng);
    if (state == State::Menu) {
        if (input.practice)
            start(true);
        else if (input.enter)
            start();
        return;
    }
    if (state == State::Finish) {
        if (input.enter)
            start();
        if (input.escape)
            returnToMenu();
        return;
    }
    if (input.escape) {
        if (state == State::Playing)
            elapsed += dt;
        state = state == State::Playing ? State::Paused : State::Playing;
        if (state == State::Paused)
            audio.stop(Sound::Slide);
        controls.capture(state == State::Playing);
        return;
    }
    if (state == State::Paused) {
        if (input.enter)
            start(practice);
        return;
    }
    if (!controls.focused()) {
        state = State::Paused;
        audio.stop(Sound::Slide);
        controls.capture(false);
        return;
    }
    controls.mouseLook(yaw, pitch);
    if (input.respawn)
        recover(ReturnReason::Manual);
    if (input.jump)
        player.buffer = .13f;
    glm::vec3 wish = controls.movement(yaw);
    float response = 1.f - std::exp(-float(dt) * 7.f);
    cameraHeight += ((player.crouched ? .48f : 1.f) - cameraHeight) * response;
    advance(dt, wish, controls.sprinting(), controls.sliding(), controls.jumpHeld());
}
void Game::advance(double dt, glm::vec3 wish, bool sprint, bool slide, bool grabHeld) {
    if (glm::dot(wish, wish) > .1f)
        facingDirection = safeNormalize(wish);
    const glm::vec3 grabDirection = grabHeld ? facingDirection : glm::vec3(0.f);
    float targetYaw = glm::degrees(std::atan2(-facingDirection.x, -facingDirection.z));
    float turn = std::remainder(targetYaw - avatarYaw, 360.f);
    // Apply visual easing every display frame, independently of the physics ticks.
    float blend = -std::expm1(-12.f * float(std::min(dt, .05)));
    avatarYaw = std::remainder(avatarYaw + turn * blend, 360.f);
    elapsed += dt;
    // Bound physics catch-up after a slow frame while keeping the time attack on the real clock.
    accumulator += std::min(dt, .05);
    constexpr double physicsTick = 1. / 120;
    while (accumulator >= physicsTick) {
        const Player before = player;
        if (!practice) {
            walls.erase(std::remove_if(walls.begin(), walls.end(), [](const Platform &solid) {
                            return solid.courseObstacle;
                        }),
                        walls.end());
            auto obstacleSolids = makeCourseObstacleColliders(static_cast<float>(elapsed));
            walls.insert(walls.end(), obstacleSolids.begin(), obstacleSolids.end());
        }
        physics(player, map, wish, sprint, float(physicsTick), walls, slide, grabDirection);
        updateMovementFeedback(before, float(physicsTick));
        accumulator -= physicsTick;
        if (player.p.y < (practice ? -12.f : streetLevel))
            recover(ReturnReason::Fall);
        else if (player.checkpoint > before.checkpoint && player.checkpoint < int(map.size()) - 1) {
            audio.play(Sound::Checkpoint);
            checkpointNotice = L"체크포인트 도달";
            noticeUntil = elapsed + 1.6;
        }
        if (!practice && player.ground && player.furthest == int(map.size() - 1)) {
            finish();
            break;
        }
    }
}

void Game::returnToMenu() {
    state = State::Menu;
    controls.capture(false);
}
