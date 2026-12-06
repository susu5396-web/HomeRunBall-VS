#pragma once

#include "core/vector.hpp"
#include <vector>

struct Platform {
    glm::vec3 p{0.f}, s{0.f};
    bool checkpoint = false;
    bool wall = false;
    float slopeZ = 0;
    int apartmentSeed = -1;
    bool isRooftopUnit = false;
    bool courseObstacle = false;
    bool knocksPlayerBack = false;
    glm::vec3 rotationPivot{0.f};
    float angularSpeed = 0;
    bool pushesPlayer = false;
    glm::vec3 movementVelocity{0.f};
};

enum class CourseObstacleType { JumpSlide, Rotating, Stretching, SlideTunnel };

struct CourseObstacle {
    CourseObstacleType type;
    glm::vec3 p;
    glm::vec3 s;
    int side = 0;
    float speed = 0;
    float phase = 0;
};

constexpr float streetLevel = -24.f;
constexpr float rotatingBarLength = 5.2f;
constexpr float slideTunnelBottom = .85f;
constexpr float slideTunnelTop = 4.45f;

std::vector<Platform> makeMap();
std::vector<Platform> makeWalls(const std::vector<Platform> &map);
float top(const Platform &b);
float surfaceAt(const Platform &b, float z);

std::vector<Platform> makePracticeFloor();
std::vector<Platform> makePracticeObstacles();
const std::vector<CourseObstacle> &courseObstacles();
std::vector<Platform> makeCourseObstacleColliders(float time);
