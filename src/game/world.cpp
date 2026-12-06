#include "game/world.hpp"
#include <algorithm>
#include <glm/trigonometric.hpp>

namespace {
struct TileSpec {
    float x, z, width, length;
    int wallSide = 0;
    bool checkpoint = false;
};

// Layout transcribed from ensu/tile 1.cpp. The route advances along -Z.
constexpr TileSpec course[] = {
    {0, 0, 14, 10},
    {1, -11, 11, 6, -1}, {-1, -20, 11, 6, 1}, {1, -29, 11, 6, -1},
    {0, -42, 14, 10}, {-1, -54, 11, 6, -1}, {1, -63, 11, 6, 1},
    {0, -77, 14, 14, 0, true},
    {1, -90, 10, 5, -1}, {-1, -98, 10, 5, 1}, {2, -106, 10, 5, -1}, {-1, -114, 10, 5, 1},
    {0, -126, 14, 10}, {-2, -138, 10, 5, -1}, {1, -146, 10, 5, 1}, {-1, -154, 10, 5, -1},
    {0, -166, 14, 10}, {2, -178, 10, 5, 1}, {-2, -186, 10, 5, -1},
    {0, -200, 14, 14, 0, true},
    {-2, -213, 9, 4.5f, -1}, {3, -222, 9, 4.5f, 1}, {-3, -231, 9, 4.5f, -1}, {2, -240, 9, 4.5f, 1},
    {0, -252, 14, 10}, {-3, -264, 9, 4.5f, -1}, {3, -273, 9, 4.5f, 1}, {1, -282, 9, 4.5f, 1},
    {-3, -291, 9, 4.5f, -1}, {0, -303, 14, 10}, {3, -315, 9, 4.5f, 1}, {-3, -324, 9, 4.5f, -1},
    {2, -333, 9, 4.5f, 1}, {0, -347, 14, 14, 0, true},
    {-3, -359.5f, 8, 4, -1}, {4, -368, 8, 4, 1}, {-4, -376.5f, 8, 4, -1}, {3, -385, 8, 4, 1},
    {0, -396.5f, 14, 10}, {-4, -408, 8, 4, -1}, {4, -416.5f, 8, 4, 1}, {-4, -425, 8, 4, -1},
    {2, -433.5f, 8, 4, 1}, {0, -445, 14, 10}, {4, -456.5f, 8, 4, 1}, {-4, -465, 8, 4, -1},
    {-3, -473.5f, 8, 4, -1}, {0, -485, 14, 10}, {-4, -496.5f, 8, 4, -1}, {4, -505, 8, 4, 1},
    {0, -517.5f, 14, 14}
};

const std::vector<CourseObstacle> obstacles = {
    {CourseObstacleType::JumpSlide, {-1, 0, -18.7f}, {11, 0, 0}},
    // 1스테이지의 6m 발판: 1.8m 덕트 앞뒤에 각각 2.1m를 남긴다.
    {CourseObstacleType::SlideTunnel, {1, 0, -29}, {11, 0, 1.8f}},
    {CourseObstacleType::JumpSlide, {0, 0, -40.7f}, {14, 0, 0}},
    {CourseObstacleType::SlideTunnel, {-1, 0, -54}, {11, 0, 1.8f}},
    {CourseObstacleType::JumpSlide, {1, 0, -61.7f}, {11, 0, 0}},
    {CourseObstacleType::JumpSlide, {2, 0, -104.7f}, {10, 0, 0}},
    {CourseObstacleType::Rotating, {0, 0, -126}, {}, 0, 70, 0},
    {CourseObstacleType::JumpSlide, {-1, 0, -152.7f}, {10, 0, 0}},
    {CourseObstacleType::Rotating, {0, 0, -166}, {}, 0, -80, 90},
    // 2스테이지의 5m 발판: 1m 덕트 앞뒤에 각각 2m를 남긴다.
    {CourseObstacleType::SlideTunnel, {2, 0, -178}, {10, 0, 1}},
    {CourseObstacleType::Stretching, {3, 0, -222}, {9, 0, 4.5f}, 1, 1.5f, 0},
    {CourseObstacleType::Rotating, {0, 0, -252}, {}, 0, 95, 45},
    {CourseObstacleType::JumpSlide, {3, 0, -271.7f}, {9, 0, 0}},
    {CourseObstacleType::Rotating, {0, 0, -303}, {}, 0, -105, 90},
    {CourseObstacleType::Stretching, {-3, 0, -324}, {9, 0, 4.5f}, -1, 1.7f, 3.14f},
    {CourseObstacleType::JumpSlide, {4, 0, -366.7f}, {8, 0, 0}},
    {CourseObstacleType::Rotating, {0, 0, -396.5f}, {}, 0, 125, 0},
    {CourseObstacleType::Stretching, {4, 0, -416.5f}, {8, 0, 4}, 1, 2, 0},
    {CourseObstacleType::JumpSlide, {2, 0, -432.2f}, {8, 0, 0}},
    // -445 발판(길이 10m): 덕트 앞뒤에 각각 3.5m를 남긴다.
    {CourseObstacleType::SlideTunnel, {0, 0, -445}, {14, 0, 3}},
    {CourseObstacleType::Stretching, {-4, 0, -465}, {8, 0, 4}, -1, 2.3f, 3.14f},
    {CourseObstacleType::Rotating, {0, 0, -485}, {}, 0, -145, 90}
};
} // namespace

std::vector<Platform> makeMap() {
    std::vector<Platform> map;
    map.reserve(sizeof(course) / sizeof(course[0]));
    for (const auto &tile : course)
        map.push_back({{tile.x, -.5f, tile.z}, {tile.width, 1.f, tile.length}, tile.checkpoint});
    return map;
}

float top(const Platform &b) {
    return b.p.y + b.s.y * .5f;
}
float surfaceAt(const Platform &b, float z) {
    return top(b) + b.slopeZ * std::clamp(z - b.p.z, -b.s.z / 2, b.s.z / 2);
}

std::vector<Platform> makeWalls(const std::vector<Platform> &map) {
    std::vector<Platform> solids;
    if (map.size() != sizeof(course) / sizeof(course[0]))
        return solids;
    for (size_t i = 0; i < map.size(); ++i) {
        const auto &tile = course[i];
        if (tile.wallSide) {
            // Same 0.5 m wall, 0.5 m gap and 1 m overhang at each end as the preview.
            const float x = tile.x + tile.wallSide * (tile.width / 2 + .75f);
            solids.push_back({{x, 2.f, tile.z}, {.5f, 4.f, tile.length + 2.f}, false, true});
        }
        if (tile.checkpoint || i + 1 == map.size())
            solids.push_back({{tile.x - tile.width / 2 + 2.f, 1.f, tile.z}, {2.f, 2.f, 2.f}});
    }
    // Paired scenery is equally distant from the course centerline and outside the playable slabs.
    for (int row = 0; row < 27; ++row) {
        const float z = 2.f - row * 20.f;
        for (int side : {-1, 1}) {
            const float height = 26.f + (row * 7 % 16);
            solids.push_back({{side * 29.f, streetLevel + height / 2, z}, {14, height, 15}, false, true,
                              0, row * 2 + (side + 1) / 2});
            solids.push_back({{side * 55.f, streetLevel + (height + 8.f) / 2, z - 4.f},
                              {14, height + 8.f, 16}, false, true, 0, row * 2 + 54 + (side + 1) / 2});
        }
    }
    return solids;
}

std::vector<Platform> makePracticeFloor() {
    return {{{0, -.5f, 8}, {48, 1, 32}, true},
            {{0, -.5f, -19}, {48, 1, 10}},
            {{-8, -.5f, -11}, {32, 1, 6}},
            {{19, -.5f, -11}, {10, 1, 6}}};
}

std::vector<Platform> makePracticeObstacles() {
    return {{{-11.6f, 5, -4}, {.8f, 10, 12}, false, true},
            {{-8.4f, 5, -4}, {.8f, 10, 12}, false, true},
            {{0, .6f, 0}, {3, 1.2f, 3}},
            {{11, 1.1f, 1}, {4, .5f, .6f}},
            {{8.85f, .7f, 1}, {.3f, 1.4f, .6f}},
            {{13.15f, .7f, 1}, {.3f, 1.4f, .6f}}};
}

const std::vector<CourseObstacle> &courseObstacles() {
    return obstacles;
}

std::vector<Platform> makeCourseObstacleColliders(float time) {
    std::vector<Platform> solids;
    solids.reserve(40);
    auto add = [&](glm::vec3 position, glm::vec3 size, bool knocksPlayerBack = false) {
        solids.push_back({position, size, false, false, 0, -1, false, true, knocksPlayerBack});
    };
    for (const auto &obstacle : obstacles) {
        switch (obstacle.type) {
        case CourseObstacleType::SlideTunnel: {
            const float sideX = obstacle.s.x / 2.f - .35f;
            // 지붕 아래 0.85m: 서 있을 때(1.25m)는 막히고, 슬라이드(0.65m)는 통과한다.
            for (float side : {-1.f, 1.f})
                add({obstacle.p.x + side * sideX, .425f, obstacle.p.z},
                    {.5f, .85f, obstacle.s.z});
            // 아래 간격은 그대로 두고 윗면을 점프 최고 높이보다 높인다.
            add({obstacle.p.x, (slideTunnelBottom + slideTunnelTop) / 2.f, obstacle.p.z},
                {obstacle.s.x - .2f, slideTunnelTop - slideTunnelBottom, obstacle.s.z});
            break;
        }
        case CourseObstacleType::JumpSlide: {
            const float span = obstacle.s.x - .4f;
            const float offset = span / 2.f - .25f;
            for (float side : {-1.f, 1.f})
                add({obstacle.p.x + side * offset, .4f, obstacle.p.z}, {.5f, .8f, .6f});
            add({obstacle.p.x, 1.f, obstacle.p.z}, {span, .4f, .6f});
            break;
        }
        case CourseObstacleType::Rotating: {
            add({obstacle.p.x, .6f, obstacle.p.z}, {.7f, 1.2f, .7f});
            const float angle = glm::radians(time * obstacle.speed + obstacle.phase);
            const float cosine = std::cos(angle), sine = std::sin(angle);
            const float halfLength = rotatingBarLength * .5f;
            const float halfX = std::abs(cosine) * halfLength + std::abs(sine) * .25f;
            const float halfZ = std::abs(sine) * halfLength + std::abs(cosine) * .25f;
            Platform bar;
            bar.p = {obstacle.p.x + cosine * halfLength, .6f, obstacle.p.z - sine * halfLength};
            bar.s = {2 * halfX, .6f, 2 * halfZ};
            bar.courseObstacle = true;
            bar.knocksPlayerBack = true;
            bar.rotationPivot = obstacle.p;
            bar.angularSpeed = glm::radians(obstacle.speed);
            solids.push_back(bar);
            break;
        }
        case CourseObstacleType::Stretching: {
            const float wallX = obstacle.p.x + obstacle.side * (obstacle.s.x / 2.f + .75f);
            const float fixedX = wallX - obstacle.side * .25f;
            const float phase = time * obstacle.speed + obstacle.phase;
            const float ratio = (std::sin(phase) + 1.f) / 2.f;
            const float span = .5f + obstacle.s.x * ratio;
            Platform stretchingWall;
            stretchingWall.p = {fixedX - obstacle.side * span / 2.f, 2.f, obstacle.p.z};
            stretchingWall.s = {span, 4.f, obstacle.s.z + 2.f};
            stretchingWall.courseObstacle = true;
            stretchingWall.pushesPlayer = true;
            stretchingWall.movementVelocity.x =
                -obstacle.side * obstacle.s.x * .5f * obstacle.speed * std::cos(phase);
            solids.push_back(stretchingWall);
            break;
        }
        }
    }
    return solids;
}
