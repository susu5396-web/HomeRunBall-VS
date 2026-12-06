#include "display/camera.hpp"
#include "checks.hpp"
#include "game/game.hpp"
#include "game/records.hpp"
#include <algorithm>
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>

int runSelfTests() {
    int failures = 0;
    auto check = [&](bool ok, const char *name) {
        std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
        if (!ok)
            ++failures;
    };
    {
        const glm::vec3 zero(0.f), x(1, 0, 0), y(0, 1, 0), z(0, 0, 1);
        const glm::vec3 unitDiagonal = safeNormalize(x + z);
        check(Player{}.v == zero && CameraView{}.eye == zero && Platform{}.p == zero, "zero-initialized game vectors");
        check((x + y) - y == x && glm::dot(x, y) == 0 && glm::cross(x, y) == z, "vector arithmetic and basis");
        check(glm::length(3.f * x + 4.f * y) == 5 && glm::distance(3.f * x, 4.f * y) == 5, "length and distance");
        check(safeNormalize(zero) == zero && safeNormalize(.00001f * x) == zero &&
              safeNormalize(.0001f * x) == zero && safeNormalize(.00011f * x).x > .999f,
              "normalization threshold including zero and boundary");
        check(std::isfinite(glm::length(unitDiagonal)) && std::abs(glm::length(unitDiagonal) - 1.f) < .00001f,
              "finite unit diagonal direction");
        const glm::mat4 identity(1.f);
        const glm::vec4 point(x, 1);
        glm::mat4 model = glm::translate(identity, glm::vec3(1, 2, 3));
        model = glm::rotate(model, glm::radians(90.f), y);
        model = glm::scale(model, glm::vec3(2, 3, 4));
        check(identity * point == point && glm::distance(model * point, glm::vec4(1, 2, 1, 1)) < .00001f,
              "identity and ordered translation rotation scale");
        const glm::vec3 eye(2, 3, 4);
        const auto view = glm::lookAt(eye, eye+x, y);
        check(glm::length(glm::vec3(view * glm::vec4(eye,1))) < .00001f &&
              glm::distance(view * glm::vec4(eye+x,1),glm::vec4(0,0,-1,1)) < .00001f, "view origin and forward");
        const auto projection = worldProjection(70, 1280, 800);
        auto depth = [&](float d) {
            auto clip = projection * glm::vec4(0, 0, -d, 1);
            return clip.z / clip.w;
        };
        check(std::abs(depth(.04f)+1) < .00001f && std::abs(depth(300)-1) < .00001f &&
              std::abs(projection[1][1]/projection[0][0]-1.6f) < .00001f &&
              worldProjection(89,1280,800)[1][1] < projection[1][1], "perspective clipping, aspect and wider sprint FOV");
        check(glm::distance(hudProjection()*glm::vec4(1280,800,0,1),glm::vec4(1,-1,0,1)) < .00001f &&
              hudProjection()*glm::vec4(0,0,0,1) == glm::vec4(-1,1,0,1), "HUD maps both screen corners");
        Platform ramp{{2,3,-4},{6,2,8},false,false,.16f};
        for (float offset : {-4.f, 0.f, 4.f}) {
            const float worldZ = ramp.p.z + offset;
            const auto vertex = slopeTransform(ramp)*glm::vec4(ramp.p.x,top(ramp),worldZ,1);
            check(std::abs(vertex.y - surfaceAt(ramp,worldZ)) < .00001f, "rendered ramp matches collision surface");
        }
    }
    std::mt19937 colorTestRng(12345);
    bool vividColours = true;
    for (int i = 0; i < 512; ++i) {
        Color c = vividColor(colorTestRng);
        float brightest = std::max({c.r, c.g, c.b});
        float darkest = std::min({c.r, c.g, c.b});
        vividColours = vividColours && brightest >= .90f && brightest <= 1.f && brightest - darkest >= .70f;
    }
    check(vividColours, "random player colours stay bright and saturated");
    constexpr float dt = 1.f / 120;
    auto turnRight = [](int fps) {
        Game game(nullptr);
        for (int frame = 0; frame < fps / 10; ++frame)
            game.advance(1. / fps, {1, 0, 0}, false, false);
        return game.avatarYaw;
    };
    float turn = turnRight(30);
    check(turn < -60 && turn > -66 && std::abs(turn - turnRight(120)) < .001f,
          "avatar turns gradually at the same rate across frame rates");
    Game turningBack(nullptr);
    turningBack.avatarYaw = 179;
    turningBack.advance(dt, {.02f, 0, 1}, false, false);
    float releasedYaw = turningBack.avatarYaw;
    turningBack.advance(dt, {}, false, false);
    check(releasedYaw > 179 && turningBack.avatarYaw > releasedYaw,
          "avatar takes the short turn across 180 degrees and finishes after key release");
    auto map = makeMap(), walls = makeWalls(map);
    const auto obstacleDefinitions = courseObstacles();
    const auto obstacleColliders = makeCourseObstacleColliders(0.f);
    int jumpSlideCount = 0, rotatingCount = 0, stretchingCount = 0, tunnelCount = 0;
    const float jumpSlideZ[] = {-18.7f, -40.7f, -61.7f, -104.7f, -152.7f, -271.7f, -366.7f, -432.2f};
    int jumpSlideIndex = 0;
    bool jumpSlidePositionsMatch = true;
    for (const auto &obstacle : obstacleDefinitions) {
        if (obstacle.type == CourseObstacleType::JumpSlide) {
            jumpSlidePositionsMatch =
                jumpSlidePositionsMatch &&
                jumpSlideIndex < int(sizeof(jumpSlideZ) / sizeof(jumpSlideZ[0])) &&
                std::abs(obstacle.p.z - jumpSlideZ[jumpSlideIndex]) < .001f;
            ++jumpSlideIndex;
            ++jumpSlideCount;
        }
        rotatingCount += obstacle.type == CourseObstacleType::Rotating;
        stretchingCount += obstacle.type == CourseObstacleType::Stretching;
        if (obstacle.type == CourseObstacleType::SlideTunnel) {
            ++tunnelCount;
            const bool firstStage = (obstacle.p.z == -29.f && obstacle.p.x == 1.f) ||
                                    (obstacle.p.z == -54.f && obstacle.p.x == -1.f);
            check((firstStage && obstacle.s.z == 1.8f && (6.f - obstacle.s.z) / 2.f == 2.1f) ||
                      (obstacle.p.z == -178.f && obstacle.p.x == 2.f &&
                       obstacle.s.z == 1.f && (5.f - obstacle.s.z) / 2.f == 2.f) ||
                      (obstacle.p.z == -445.f && obstacle.s.z == 3.f &&
                       (10.f - obstacle.s.z) / 2.f == 3.5f),
                  "slide tunnel leaves landing space on both ends of its tile");
        }
    }
    check(jumpSlideCount == 8 && rotatingCount == 6 && stretchingCount == 4 &&
              tunnelCount == 4 && obstacleColliders.size() == 52,
          "course obstacle layout generates collision boxes for every obstacle part");
    const auto tunnelRoof = std::find_if(obstacleColliders.begin(), obstacleColliders.end(),
        [](const Platform& solid) { return solid.p.z == -445.f && solid.s.x > 10.f; });
    check(tunnelRoof != obstacleColliders.end() &&
              tunnelRoof->p.y - tunnelRoof->s.y / 2.f > .65f &&
              tunnelRoof->p.y - tunnelRoof->s.y / 2.f < 1.25f,
          "slide tunnel clears crouched player but blocks standing player");
    check(tunnelRoof != obstacleColliders.end() &&
              tunnelRoof->p.y + tunnelRoof->s.y / 2.f > 3.4f,
          "slide tunnel roof is taller than normal jump height");
    check(jumpSlidePositionsMatch && jumpSlideIndex == 8,
          "jump-slide obstacles are shifted 5 m toward the start");
    check(std::all_of(obstacleColliders.begin(), obstacleColliders.end(),
                      [](const Platform &solid) { return solid.courseObstacle; }),
          "course obstacle collision boxes are tagged for separate rendering");
    const std::vector<Platform> obstacleTestFloor = {{{-1, -.5f, -18.7f}, {20, 1, 8}, true}};
    Player obstacleRunner;
    obstacleRunner.p = {-1, 0, -16.7f};
    obstacleRunner.v = {0, 0, -18};
    obstacleRunner.ground = true;
    for (int tick = 0; tick < 120; ++tick)
        physics(obstacleRunner, obstacleTestFloor, {0, 0, -1}, true, dt, obstacleColliders);
    check(obstacleRunner.p.z > -18.15f && obstacleRunner.p.z < -18.f &&
              std::abs(obstacleRunner.v.z) < .001f,
          "standing player is blocked by the shifted first course obstacle");
    Player rotatingPivotRunner;
    rotatingPivotRunner.p = {0, 0, -126};
    rotatingPivotRunner.ground = true;
    physics(rotatingPivotRunner, map, {}, false, dt, obstacleColliders);
    check(horizontalSpeed(rotatingPivotRunner) < .001f && rotatingPivotRunner.ground,
          "rotating obstacle pivot does not launch player");
    Player rotatingObstacleRunner;
    rotatingObstacleRunner.p = {5.5f, 0, -126};
    rotatingObstacleRunner.ground = true;
    physics(rotatingObstacleRunner, map, {}, false, dt, obstacleColliders);
    check(rotatingObstacleRunner.v.x > 6.f && rotatingObstacleRunner.v.z < -10.f &&
              horizontalSpeed(rotatingObstacleRunner) > 14.f && rotatingObstacleRunner.v.y > 7.f &&
              !rotatingObstacleRunner.ground && rotatingObstacleRunner.obstacleContact,
          "rotating obstacle transfers its spin into a strong player launch");
    Player stretchingObstacleRunner;
    stretchingObstacleRunner.p = {3.1f, 0, -222};
    stretchingObstacleRunner.ground = true;
    physics(stretchingObstacleRunner, map, {}, false, dt, obstacleColliders);
    check(stretchingObstacleRunner.v.x < -12.f && stretchingObstacleRunner.ground &&
              !stretchingObstacleRunner.crouched,
          "expanding obstacle strongly pushes player while preserving upright stance");
    Game slowFrame(nullptr);
    slowFrame.player.ground = true;
    slowFrame.advance(.25, {0, 0, -1}, true, false);
    check(slowFrame.elapsed == .25 && horizontalSpeed(slowFrame.player) > 0 &&
              horizontalSpeed(slowFrame.player) <= 1.26f,
          "slow frames count real elapsed time while limiting physics catch-up");
    std::vector<Platform> floor = {{{0, -.5f, 0}, {200, 1, 200}, true}};
    Game jumpAnimation(nullptr);
    jumpAnimation.practice = true;
    jumpAnimation.map = floor;
    jumpAnimation.walls.clear();
    jumpAnimation.player.p = {0, 0, 0};
    jumpAnimation.player.ground = true;
    jumpAnimation.player.buffer = .13f;
    jumpAnimation.advance(dt, {}, false, false);
    check(jumpAnimation.avatarSquash > .1f && !jumpAnimation.player.ground,
          "jump takeoff adds a brief avatar squash");
    Game landingAnimation(nullptr);
    landingAnimation.practice = true;
    landingAnimation.map = floor;
    landingAnimation.walls.clear();
    landingAnimation.player.p = {0, .02f, 0};
    landingAnimation.player.v.y = -4.f;
    landingAnimation.player.jumpArc = true;
    landingAnimation.advance(dt, {}, false, false);
    check(landingAnimation.player.ground && landingAnimation.avatarSquash > .04f,
          "landing squash scales with impact");
    const auto practiceWalls = makePracticeObstacles();
    auto jumpRise = [&](float startX, bool wallKick) {
        Player runner;
        runner.p = {startX, wallKick ? 1.f : 0.f, -4.f};
        runner.ground = !wallKick;
        runner.buffer = .13f;
        float takeoff = runner.p.y, peak = takeoff;
        for (int tick = 0; tick < 240; ++tick) {
            physics(runner, floor, {}, false, dt, practiceWalls);
            peak = std::max(peak, runner.p.y);
            if (runner.v.y <= 0)
                break;
        }
        return peak - takeoff;
    };
    float openRise = jumpRise(20.f, false);
    float besideWallRise = jumpRise(-10.88f, false);
    float kickRise = jumpRise(-10.88f, true);
    std::cout << "Jump rise (m): open=" << openRise << " beside wall=" << besideWallRise
              << " kick across corridor=" << kickRise << '\n';
    check(std::abs(besideWallRise - openRise) < .02f && std::abs(kickRise - openRise) < .02f,
          "wall contact during ascent preserves normal jump height");
    auto stepCount = [&](bool sprint) {
        Game gait(nullptr);
        gait.practice = true;
        gait.map = floor;
        gait.walls.clear();
        gait.player.p = glm::vec3(0.f);
        gait.player.ground = true;
        gait.player.v.z = sprint ? -18.f : -9.f;
        int steps = 0;
        for (int tick = 0; tick < 240; ++tick) {
            float before = gait.stepPhase;
            gait.advance(1. / 120, {0, 0, -1}, sprint, false);
            if ((std::cos(glm::pi<float>() * before) > 0) != (std::cos(glm::pi<float>() * gait.stepPhase) > 0))
                ++steps;
        }
        return steps;
    };
    int walkSteps = stepCount(false), runSteps = stepCount(true);
    check(walkSteps == 7 && runSteps == 11, "ground cadence follows walking and sprinting speed");
    Game still(nullptr);
    still.practice = true;
    still.player.ground = true;
    still.advance(.05, {}, false, false);
    still.player.ground = false;
    still.player.p.y = 6;
    still.player.v.z = -18;
    still.advance(.05, {}, false, false);
    check(still.stepPhase == 0, "standing still and moving through the air do not advance footfalls");

    Player p;
    for (int i = 0; i < 120; i++)
        physics(p, map, {}, false, dt, walls);
    check(p.ground && std::abs(p.p.y) < .001f, "stable ground collision");
    p.buffer = .13f;
    physics(p, map, {}, false, dt, walls);
    check(p.v.y > 12 && !p.ground, "jump impulse");
    float apex = 0;
    for (int i = 0; i < 170; i++) {
        physics(p, map, {}, false, dt, walls);
        apex = std::max(apex, p.p.y);
    }
    check(apex > 3.3f && apex < 3.6f && p.ground, "higher jump and stable landing");
    p = Player{};
    p.p = {0, 0, 0};
    p.ground = true;
    for (int i = 0; i < 12; i++)
        physics(p, floor, {0, 0, -1}, true, dt);
    float initial = horizontalSpeed(p);
    for (int i = 0; i < 120; i++)
        physics(p, floor, {0, 0, -1}, true, dt);
    check(initial > 1 && initial < 4 && std::abs(horizontalSpeed(p) - 18) < .01f,
          "gradual acceleration to 18 m/s");
    p.buffer = .13f;
    physics(p, floor, {0, 0, -1}, true, dt);
    float launch = horizontalSpeed(p), z = p.p.z;
    for (int i = 0; i < 50; i++)
        physics(p, floor, {}, false, dt);
    check(!p.ground && std::abs(horizontalSpeed(p) - launch) < .001f && z - p.p.z > 7,
          "airborne momentum persists without input");
    Player braking;
    braking.p.y = 20;
    braking.v = {0, 3, -18};
    Player coasting = braking;
    for (int i = 0; i < 24; ++i) {
        physics(braking, {}, {0, 0, 1}, false, dt);
        physics(coasting, {}, {}, false, dt);
    }
    check(std::abs(braking.v.z) < .01f && coasting.v.z == -18 && braking.v.y == coasting.v.y,
          "opposite air input stops sprint momentum in 0.2 seconds without changing gravity");
    for (int i = 0; i < 12; ++i)
        physics(braking, {}, {0, 0, 1}, false, dt);
    check(braking.v.z > 0 && braking.v.z < 2, "sustained reverse input transitions to normal air acceleration");

    glm::vec3 diagonal = safeNormalize({1, 0, 1});
    glm::vec3 tangent{diagonal.z, 0, -diagonal.x};
    Player turning;
    turning.p.y = 20;
    turning.v = {0, 0, -18};
    float drift = glm::dot(turning.v, tangent);
    for (int i = 0; i < 30; ++i)
        physics(turning, {}, diagonal, false, dt);
    check(turning.v.z > -10.f && glm::dot(turning.v, tangent) < drift * .5f,
          "diagonal air input sheds sideways drift and redirects flight");
    Player strafing;
    strafing.v = {0, 0, -18};
    physics(strafing, {}, {1, 0, 0}, true, dt);
    check(strafing.v.z > -18 && strafing.v.x > 0,
          "sideways air input reduces old momentum and builds speed in the requested direction");

    auto jumpDistance = [&](bool slide) {
        Player q;
        q.p = {0, 0, 30};
        q.ground = true;
        q.v = {0, 0, -18};
        if (slide)
            physics(q, floor, {0, 0, -1}, true, dt, {}, true);
        float start = q.p.z;
        q.buffer = .13f;
        for (int i = 0; i < 190; i++) {
            physics(q, floor, {0, 0, -1}, true, dt, {}, slide);
            if (i > 2 && q.ground)
                break;
        }
        return start - q.p.z;
    };
    float runDistance = jumpDistance(false), slideDistance = jumpDistance(true);
    std::cout << "Jump distance: run=" << runDistance << "m slide=" << slideDistance << "m\n";
    check(runDistance > 14.5f && runDistance < 16.f &&
              slideDistance > 20.f && slideDistance < 22.f,
          "shorter jump range keeps slide jump farther than sprint jump");
    p = Player{};
    p.p = {0, 0, 3};
    p.ground = true;
    p.v = {0, 0, -18};
    std::vector<Platform> gate = {{{0, 1.15f, 0}, {4, .6f, .65f}}};
    bool under = false;
    for (int i = 0; i < 38; i++) {
        physics(p, floor, {0, 0, -1}, true, dt, gate, true);
        if (std::abs(p.p.z) < .3f)
            under = p.crouched;
    }
    check(under && p.p.z < -2 && p.sliding, "crouched collider passes under low gate");
    physics(p, floor, {}, false, dt, gate, false);
    check(!p.crouched && !p.sliding, "stand up after clearing gate");
    p = Player{};
    p.p = {0, 0, 0};
    p.ground = true;
    p.crouched = true;
    physics(p, floor, {}, false, dt, gate, false);
    check(p.crouched, "blocked headroom prevents standing through ceiling");
    p = Player{};
    p.p = {0, 0, 3};
    p.ground = true;
    p.v = {0, 0, -18};
    for (int i = 0; i < 35; i++)
        physics(p, floor, {0, 0, -1}, true, dt, gate, false);
    check(p.p.z >= .64f, "standing player is blocked by low gate");
    // The imported course follows the authored -Z centerline and has three save points.
    check(map.size() == 51 && map.front().p == glm::vec3(0, -.5f, 0) &&
              map.back().p == glm::vec3(0, -.5f, -517.5f), "imported course start and goal");
    int checkpoints = 0;
    for (const auto &tile : map)
        if (tile.checkpoint) {
            const float expected[] = {-77.f, -200.f, -347.f};
            check(checkpoints < 3 && tile.p.x == 0 && tile.p.z == expected[checkpoints],
                  "checkpoint matches authored centerline");
            ++checkpoints;
        }
    check(checkpoints == 3, "three course checkpoints");
    bool centered = true, pairedScenery = true;
    for (const auto &tile : map)
        centered = centered && std::abs(tile.p.x) <= 4.f && top(tile) == 0;
    for (const auto &solid : walls)
        if (solid.apartmentSeed >= 0) {
            pairedScenery = pairedScenery && std::abs(solid.p.x) >= 29.f;
            const auto pair = std::find_if(walls.begin(), walls.end(), [&](const Platform &other) {
                return other.apartmentSeed >= 0 && other.p.x == -solid.p.x &&
                       other.p.z == solid.p.z && other.s == solid.s;
            });
            pairedScenery = pairedScenery && pair != walls.end();
        }
    check(centered && pairedScenery, "course stays centered with mirrored scenery");
    for (int cp : {7, 19, 33}) {
        Player landing;
        landing.p = {map[cp].p.x, 2.f, map[cp].p.z};
        for (int tick = 0; tick < 120 && !landing.ground; ++tick)
            physics(landing, map, {}, false, dt, walls);
        check(landing.ground && landing.checkpoint == cp, "checkpoint activates on landing");
        respawn(landing, map, ReturnReason::Fall);
        check(landing.falls == 1 && landing.p.x == 0 &&
                  landing.p.z > map[cp].p.z + 1.f && landing.p.z < map[cp].p.z + 5.f,
              "checkpoint respawn stays on its platform and clear of marker");
    }
    Player finisher;
    finisher.p = {0, 2.f, map.back().p.z};
    for (int tick = 0; tick < 120 && !finisher.ground; ++tick)
        physics(finisher, map, {}, false, dt, walls);
    check(finisher.ground && finisher.furthest == int(map.size()) - 1,
          "goal platform is reachable by collision and completes course");
    p = Player{};
    p.p = {0, 5, 0};
    p.v = {0, 0, -100};
    physics(p, floor, {0, 0, -1}, true, dt);
    check(horizontalSpeed(p) <= 27.001f, "speed remains bounded");
    check(timeText(61.239) == L"01:01.23", "time formatting");
    auto mantle = [&](bool platform, bool wall, bool blocked, int heldTicks) {
        std::vector<Platform> platforms = floor, objects;
        Platform ledge{{0, .6f, 0}, {3, 1.2f, 2}, true, wall};
        (platform ? platforms : objects).push_back(ledge);
        if (blocked)
            objects.push_back({{0, 2, 0}, {3, .3f, 2}});
        Player runner;
        runner.p = {0, 0, 1.32f};
        runner.ground = true;
        for (int i = 0; i < 90; ++i)
            physics(runner, platforms, {}, false, dt, objects, false, i < heldTicks ? glm::vec3{0, 0, -1} : glm::vec3(0.f));
        return runner;
    };
    check(mantle(true, false, false, 90).checkpoint == 1, "mantling a platform triggers checkpoint landing");
    check(mantle(false, true, false, 90).p.y > 1 && mantle(false, false, false, 90).p.y > 1,
          "walls and ordinary obstacles share mantle detection");
    check(mantle(false, false, true, 90).p.y < .01f, "mantle rejects obstructed landing");
    check(mantle(false, false, false, 5).p.y < .01f, "brief hold does not start a mantle");
    glm::vec3 pivot{0, .78f, 0};
    bool aligned = true;
    for (float yaw : {0.f, .7f, -1.8f})
        for (float pitch : {-.15f, .22f, 1.1f}) {
            CameraView view = shoulderView(pivot, yaw, pitch, {}, {});
            glm::vec3 heading = safeNormalize({view.direction.x, 0, view.direction.z});
            aligned = aligned && glm::dot(heading, horizontalForward(yaw)) > .9999f;
        }
    check(aligned, "shoulder camera heading matches forward movement across yaw and pitch");
    Platform frontGate{{0, 1.15f, -.65f}, {4, .6f, .65f}};
    CameraView front = shoulderView(pivot, 0, .22f, {}, {frontGate});
    check(front.eye.z > 3, "facing a gate keeps the camera behind the runner");
    Platform rear{{0, 1, 1}, {4, 4, .02f}};
    CameraView clipped = shoulderView(pivot, 0, .22f, {rear}, {});
    check(clipped.eye.z > .7f && clipped.eye.z < .84f && clipped.direction.z < -.9f,
          "thin obstruction shortens the boom without turning the view");
    Platform side{{1, 1, 0}, {1, 4, 20}};
    CameraView tucked = shoulderView(pivot, 0, .22f, {}, {side});
    check(tucked.eye.x < .34f && tucked.eye.z > 3, "side wall tucks shoulder while retaining rear view");
    auto trainingFloor = makePracticeFloor(), stations = makePracticeObstacles();
    Player trainee;
    trainee.p = {0, 0, 4};
    for (int i = 0; i < 150; ++i)
        physics(trainee, trainingFloor, {0, 0, -1}, false, dt, stations);
    check(trainee.ground && trainee.p.y == 0 && trainee.p.z > 1.8f, "contact alone cannot lift player onto box");
    trainee.p = {0, 0, 4};
    for (int i = 0; i < 150; ++i)
        physics(trainee, trainingFloor, {0, 0, -1}, false, dt, stations, false, {0, 0, -1});
    check(trainee.p.y == 0 && !trainee.climbing, "holding space before reaching box cannot start a mantle");
    physics(trainee, trainingFloor, {}, false, dt, stations);
    trainee.buffer = .13f;
    float exitSpeed = 0;
    for (int i = 0; i < 80; ++i) {
        bool wasClimbing = trainee.climbing;
        physics(trainee, trainingFloor, {}, false, dt, stations, false, {0, 0, -1});
        if (wasClimbing && !trainee.climbing)
            exitSpeed = -trainee.v.z;
    }
    check(exitSpeed > 7.9f && exitSpeed < 8.1f && horizontalSpeed(trainee) < .01f,
          "mantle completion gives a forward impulse that decays without input");
    check(trainee.ground && std::abs(trainee.p.y - 1.2f) < .001f, "fresh hold at practice box completes mantle");
    trainee = Player{};
    trainee.p = {11, 0, -11};
    for (int i = 0; i < 180; ++i)
        physics(trainee, trainingFloor, {}, false, dt, stations);
    respawn(trainee, trainingFloor, ReturnReason::Fall);
    check(trainee.falls == 1 && trainee.p.z == 12, "practice respawn returns to entry");

    trainee = Player{};
    trainee.p = {11, 0, -11};
    for (int i = 0; i < 180; ++i)
        physics(trainee, trainingFloor, {}, false, dt, stations);
    check(trainee.p.y < -12, "practice pit has no collision floor");
    trainee = Player{};
    trainee.p = {11, 0, 10};
    trainee.ground = true;
    for (int i = 0; i < 125; ++i)
        physics(trainee, trainingFloor, {0, 0, -1}, true, dt, stations, trainee.p.z < 4);
    check(trainee.p.z < 0 && trainee.ground, "slide clears practice hurdle");

    trainee = Player{};
    trainee.p = {-10.88f, 2, 0};
    int kicks = 0;
    for (int i = 0; i < 125 && kicks < 3; ++i) {
        if (trainee.wallId >= 0)
            trainee.buffer = .13f;
        int previousWall = trainee.lastWall;
        physics(trainee, trainingFloor, {}, false, dt, stations);
        if (trainee.lastWall >= 0 && trainee.lastWall != previousWall)
            ++kicks;
    }
    check(kicks == 3, "practice corridor supports consecutive alternating wall kicks");
    Game retry(nullptr);
    retry.elapsed = 15;
    retry.player.checkpoint = 7;
    retry.recover(ReturnReason::Manual);
    check(retry.player.falls == 0 && retry.elapsed == 15 && retry.player.checkpoint == 7 &&
              retry.noticeUntil > retry.elapsed, "manual checkpoint return preserves time and fall count");
    retry.player.p.y = streetLevel - 1;
    retry.advance(.02, {}, false, false);
    check(retry.player.falls == 1 && retry.elapsed > 15 && retry.player.p.y > 0,
          "fall recovery increments falls once and keeps the run clock");
    std::vector<double> scores;
    auto first = addFinishTime(scores, 61.75);
    auto faster = addFinishTime(scores, 60.25);
    auto tied = addFinishTime(scores, 60.251);
    check(first.row == 0 && faster.row == 0 && faster.comparison.find(L"00:01.50") != std::wstring::npos &&
              tied.comparison == L"개인 최고와 같은 시간", "finish compares first, faster and displayed tie times");
    scores = {10, 11, 12, 13, 14};
    auto outside = addFinishTime(scores, 17);
    auto inside = addFinishTime(scores, 12.5);
    check(outside.row == -1 && inside.row == 3 && scores.size() == 5 && scores.back() == 13,
          "only qualifying finish is highlighted in sorted top five");
    return failures ? 1 : 0;
}
