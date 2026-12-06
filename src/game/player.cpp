#include "game/player.hpp"
#include <glm/vec2.hpp>
#include <algorithm>

float horizontalSpeed(const Player &p) {
    return glm::length(glm::vec2(p.v.x, p.v.z));
}

namespace {
constexpr float radius = .32f, height = 1.25f, crouchHeight = .65f;
constexpr float gravity = 22.f, jumpGravity = 38.5f, runSpeed = 18.f;
constexpr float mantleExitSpeed = 8.f;
constexpr float airAcceleration = 15.f, reverseBraking = 90.f, lateralBraking = 90.f;
constexpr float rotatingObstacleOutwardImpulse = 7.f, rotatingObstacleVelocityTransfer = 2.2f;
constexpr float rotatingObstacleUpwardSpeed = 7.f, rotatingObstacleLiftTransfer = .45f;
constexpr float rotatingObstacleSafeRadius = 1.f;
constexpr float stretchingObstaclePushMultiplier = 2.f;

float playerHeight(const Player &p) {
    return p.crouched ? crouchHeight : height;
}
bool overlap(glm::vec3 p, const Platform &b, float h = height) {
    // Compare against the same face coordinates used to stop movement. Subtracting
    // the center again can round a flush contact into a penetration on the next axis.
    float halfX = b.s.x * .5f + radius, halfZ = b.s.z * .5f + radius;
    return p.x > b.p.x - halfX && p.x < b.p.x + halfX && p.z > b.p.z - halfZ && p.z < b.p.z + halfZ &&
           p.y < surfaceAt(b, p.z) - .00001f && p.y + h > surfaceAt(b, p.z) - b.s.y + .00001f;
}
bool overlapsRotatingHazard(glm::vec3 p, const Platform &b, float h) {
    if (!b.knocksPlayerBack ||
        glm::length(glm::vec2(p.x - b.rotationPivot.x, p.z - b.rotationPivot.z)) < rotatingObstacleSafeRadius)
        return false;
    return overlap(p, b, h);
}
void limitSpeed(Player &p, float limit) {
    float speed = horizontalSpeed(p);
    if (speed > limit) {
        p.v.x *= limit / speed;
        p.v.z *= limit / speed;
    }
}
void bounceFromObstacle(Player &p, const Platform &b) {
    const float dx = p.p.x - b.p.x, dz = p.p.z - b.p.z;
    const float penetrationX = b.s.x * .5f + radius - std::abs(dx);
    const float penetrationZ = b.s.z * .5f + radius - std::abs(dz);
    glm::vec3 normal(0.f);
    if (penetrationX < penetrationZ) {
        normal.x = dx < 0 ? -1.f : 1.f;
        if (std::abs(dx) < .001f && p.v.x != 0)
            normal.x = p.v.x > 0 ? -1.f : 1.f;
    } else {
        normal.z = dz < 0 ? -1.f : 1.f;
        if (std::abs(dz) < .001f && p.v.z != 0)
            normal.z = p.v.z > 0 ? -1.f : 1.f;
    }
    const glm::vec3 radiusVector{p.p.x - b.rotationPivot.x, 0, p.p.z - b.rotationPivot.z};
    const glm::vec3 surfaceVelocity{b.angularSpeed * radiusVector.z, 0, -b.angularSpeed * radiusVector.x};
    const glm::vec3 launch = normal * rotatingObstacleOutwardImpulse +
                             surfaceVelocity * rotatingObstacleVelocityTransfer;
    p.v.x = launch.x;
    p.v.z = launch.z;
    p.v.y = rotatingObstacleUpwardSpeed +
            std::min(glm::length(glm::vec2(surfaceVelocity.x, surfaceVelocity.z)) *
                         rotatingObstacleLiftTransfer,
                     4.f);
    p.ground = false;
    p.crouched = p.sliding = false;
    p.jumpArc = true;
    p.wallId = -1;
    p.lastWall = -1;
    p.wallCooldown = .25f;
}
bool canStand(const Player &p, const std::vector<Platform> &map, const std::vector<Platform> &walls) {
    for (auto &b : map)
        if (overlap(p.p, b))
            return false;
    for (auto &b : walls)
        if (!b.pushesPlayer && overlap(p.p, b))
            return false;
    return true;
}
// The mantle travels vertically first, then horizontally over the lip.
bool findLedge(const Player &p, glm::vec3 direction, const std::vector<Platform> &map,
               const std::vector<Platform> &walls, glm::vec3 &target) {
    float nearest = radius + .22f;
    bool found = false;
    auto inspect = [&](const Platform &b) {
        float lip = surfaceAt(b, p.p.z);
        float rise = lip - p.p.y;
        if (rise < .06f || rise > height + .35f || p.p.y + height < lip - b.s.y - .35f)
            return;
        float x = std::clamp(p.p.x, b.p.x - b.s.x / 2, b.p.x + b.s.x / 2);
        float z = std::clamp(p.p.z, b.p.z - b.s.z / 2, b.p.z + b.s.z / 2);
        glm::vec3 toward{x - p.p.x, 0, z - p.p.z};
        float distance = glm::length(toward);
        if (distance < radius - .01f || distance >= nearest || glm::dot(toward, direction) < .7f * distance)
            return;
        glm::vec3 end{x, lip, z};
        end.x += std::clamp(b.p.x - x, -.22f, .22f);
        end.z += std::clamp(b.p.z - z, -.22f, .22f);
        end.y = surfaceAt(b, end.z);
        auto blocked = [&](const Platform &solid) {
            // Ignore roundoff where the player is flush against the side being climbed.
            if (&solid != &b && overlap(p.p, solid, height + rise))
                return true;
            Platform sweep = solid;
            sweep.s.x += std::abs(end.x - p.p.x);
            sweep.s.z += std::abs(end.z - p.p.z);
            return overlap({(p.p.x + end.x) / 2, end.y, (p.p.z + end.z) / 2}, sweep);
        };
        if (std::any_of(map.begin(), map.end(), blocked) || std::any_of(walls.begin(), walls.end(), blocked))
            return;
        nearest = distance;
        target = end;
        found = true;
    };
    for (const auto &b : map)
        inspect(b);
    for (const auto &b : walls)
        inspect(b);
    return found;
}

void climbStep(Player &p, float dt) {
    p.ground = p.crouched = p.sliding = false;
    p.wallId = p.lastWall = -1;
    p.v = glm::vec3(0.f);
    p.buffer = p.coyote = 0;
    if (p.p.y < p.ledgeTarget.y) {
        p.p.y = std::min(p.ledgeTarget.y, p.p.y + 7.f * dt);
        return;
    }
    glm::vec3 delta = p.ledgeTarget - p.p;
    float distance = glm::length(delta);
    if (distance <= 5.f * dt) {
        p.p = p.ledgeTarget;
        p.climbing = false;
        p.v = p.mantleDirection * mantleExitSpeed;
    } else
        p.p = p.p + delta * (5.f * dt / distance);
}

void findWall(Player &p, const std::vector<Platform> &map, const std::vector<Platform> &walls) {
    p.wallId = -1;
    p.wallNormal = glm::vec3(0.f);
    if (p.ground || p.wallCooldown > 0)
        return;
    // The visible balcony trim projects up to 0.25 m from the solid facade.
    constexpr float reach = .28f;
    float nearest = reach;
    auto inspect = [&](const Platform &b, int id) {
        if (b.pushesPlayer)
            return;
        const float surface = surfaceAt(b, p.p.z);
        if (p.p.y >= surface || p.p.y + playerHeight(p) <= surface - b.s.y)
            return;
        float dx = std::abs(p.p.x - b.p.x) - b.s.x / 2 - radius;
        float dz = std::abs(p.p.z - b.p.z) - b.s.z / 2 - radius;
        // Use the outermost axis of the expanded collision box, including its corners.
        float gap = std::max(dx, dz);
        if (gap < -.02f || gap >= nearest)
            return;
        glm::vec3 normal = dx > dz ? glm::vec3{p.p.x < b.p.x ? -1.f : 1.f, 0, 0}
                           : glm::vec3{0, 0, p.p.z < b.p.z ? -1.f : 1.f};
        if (id == p.lastWall && glm::dot(normal, p.lastWallNormal) > .5f)
            return;
        nearest = gap;
        p.wallId = id;
        p.wallNormal = normal;
    };
    for (size_t i = 0; i < walls.size(); ++i)
        inspect(walls[i], int(i));
    for (size_t i = 0; i < map.size(); ++i)
        inspect(map[i], int(walls.size() + i));
}
} // namespace

void physics(Player &p, const std::vector<Platform> &map, glm::vec3 wish, bool sprint, float dt,
             const std::vector<Platform> &walls, bool slide, glm::vec3 grabDirection) {
    bool holding = glm::dot(grabDirection, grabDirection) > .5f;
    // A press can arm only the ledge already in reach. Holding jump on approach never arms it.
    bool ledgeAhead = holding && !p.climbing && (!p.grabWasHeld || p.grabArmed) &&
                      findLedge(p, grabDirection, map, walls, p.ledgeTarget);
    p.grabWasHeld = holding;
    p.grabArmed = ledgeAhead;
    p.grabHeldTime = ledgeAhead ? p.grabHeldTime + dt : 0;
    if (ledgeAhead && p.grabHeldTime >= .1f) {
        p.mantleDirection = safeNormalize({p.ledgeTarget.x - p.p.x, 0, p.ledgeTarget.z - p.p.z});
        p.climbing = true;
    }
    if (p.climbing) {
        p.grabArmed = false;
        climbStep(p, dt);
        return;
    }
    p.wallCooldown = std::max(0.f, p.wallCooldown - dt);
    p.wallFlash = std::max(0.f, p.wallFlash - dt);
    p.slideCooldown = std::max(0.f, p.slideCooldown - dt);
    bool newSlide = slide && !p.slideHeld;
    p.slideHeld = slide;
    if (newSlide && p.ground && horizontalSpeed(p) > 7 && p.slideCooldown == 0) {
        p.sliding = true;
        p.slideTime = 1.1f;
        p.slideCooldown = 1.35f;
        float speed = horizontalSpeed(p);
        float boosted = std::min(maxSpeed, speed + 4.f);
        p.v.x *= boosted / speed;
        p.v.z *= boosted / speed;
    }
    if (p.sliding) {
        p.slideTime -= dt;
        if (!slide || p.slideTime <= 0 || horizontalSpeed(p) < 4)
            p.sliding = false;
    }
    p.crouched = p.sliding || (slide && p.ground) || !canStand(p, map, walls);
    p.coyote = p.ground ? .12f : std::max(0.f, p.coyote - dt);
    findWall(p, map, walls);
    bool jumped = false;
    if (!ledgeAhead && p.buffer > 0 && p.coyote > 0 && p.wallId < 0 && canStand(p, map, walls)) {
        p.v.y = p.sliding ? 18.1f : 16.3f;
        p.jumpArc = true;
        p.ground = false;
        p.crouched = false;
        p.sliding = false;
        p.coyote = 0;
        p.buffer = 0;
        jumped = true;
    } else if (!ledgeAhead && p.buffer > 0 && p.wallId >= 0) {
        // Preserve tangential momentum, push away from the wall, and add upward impulse.
        glm::vec3 lateral{p.v.x, 0, p.v.z};
        lateral = lateral - p.wallNormal * glm::dot(lateral, p.wallNormal);
        glm::vec3 tangent = safeNormalize(lateral);
        if (glm::dot(tangent, tangent) < .1f)
            tangent = safeNormalize(wish - p.wallNormal * glm::dot(wish, p.wallNormal));
        lateral = lateral + tangent * 3.5f + p.wallNormal * 9.f;
        p.v.x = lateral.x;
        p.v.z = lateral.z;
        p.v.y = 16.3f;
        p.jumpArc = true;
        p.lastWall = p.wallId;
        p.lastWallNormal = p.wallNormal;
        p.wallId = -1;
        p.wallCooldown = .23f;
        p.wallFlash = .65f;
        p.coyote = 0;
        p.buffer = 0;
        p.sliding = false;
        jumped = true;
    }
    p.buffer = std::max(0.f, p.buffer - dt);
    if (p.ground && !jumped) {
        if (p.sliding) {
            float friction = std::max(0.f, 1.f - .42f * dt);
            p.v.x *= friction;
            p.v.z *= friction;
            // Steering without destroying the slide's momentum.
            glm::vec3 velocity{p.v.x, 0, p.v.z};
            float speed = horizontalSpeed(p);
            if (glm::dot(wish, wish) > .1f) {
                velocity = safeNormalize(velocity + wish * (speed * dt * 1.3f)) * speed;
                p.v.x = velocity.x;
                p.v.z = velocity.z;
            }
        }
        else {
            // 이동키가 입력된 경우
            if (glm::dot(wish, wish) > .1f) {
                const glm::vec3 heading = safeNormalize(wish);

                // 상태에 따른 목표 이동속도
                const float target = p.crouched ? 4.f
                    : sprint ? runSpeed : 9.f;

                // 현재 입력 방향의 속도만 유지
                float speed = std::max(0.f, glm::dot(p.v, heading));

                // 가속 및 감속 처리
                speed += std::clamp(
                    target - speed,
                    -25.f * dt,
                    25.f * dt
                );

                // 이전 이동 방향의 잔여 속도 제거
                p.v.x = heading.x * speed;
                p.v.z = heading.z * speed;

            }
            else {
                // 이동키를 모두 뗐을 경우 즉시 정지
                p.v.x = 0.f;
                p.v.z = 0.f;
            }
        }
    } else {
        // No automatic aerial braking: release WASD and retain launch velocity.
        if (glm::dot(wish, wish) > .1f) {
            glm::vec3 heading = safeNormalize(wish);
            glm::vec3 lateral{heading.z, 0, -heading.x};
            float forward = glm::dot(p.v, heading);
            float drift = glm::dot(p.v, lateral);
            float brakeTime = std::clamp(-forward / reverseBraking, 0.f, dt);
            forward += reverseBraking * brakeTime;
            float target = sprint ? runSpeed : 9.f;
            forward += std::clamp(target - forward, 0.f, airAcceleration * (dt - brakeTime));
            drift -= std::clamp(drift, -lateralBraking * dt, lateralBraking * dt);
            p.v.x = heading.x * forward + lateral.x * drift;
            p.v.z = heading.z * forward + lateral.z * drift;
        }
    }
    limitSpeed(p, maxSpeed);
    bool wallGlide = p.wallId >= 0 && p.v.y <= 0 && !jumped;
    p.v.y -= (wallGlide ? 7.f : p.jumpArc ? jumpGravity : gravity) * dt;
    if (wallGlide)
        p.v.y = std::max(p.v.y, -3.5f);
    bool touchingObstacle = false;
    bool bouncedFromObstacle = false;
    for (int axis = 0; axis < 3; ++axis) {
        float *pos = axis == 0 ? &p.p.x : axis == 1 ? &p.p.z : &p.p.y;
        float *vel = axis == 0 ? &p.v.x : axis == 1 ? &p.v.z : &p.v.y;
        float motion = *vel * dt;
        if (axis == 2)
            p.ground = false;
        if (std::abs(motion) < 1e-9f)
            continue;
        float previous = *pos;
        *pos += motion;
        const Platform *groundSlope = nullptr;
        auto resolve = [&](const Platform &b, int index) {
            if (bouncedFromObstacle)
                return;
            if (axis == 1 && b.slopeZ && p.ground && std::abs(previous - b.p.z) <= b.s.z / 2 + radius &&
                std::abs(p.p.x - b.p.x) < b.s.x / 2 + radius &&
                std::abs(p.p.y - surfaceAt(b, previous)) < .0001f) {
                groundSlope = &b;
                return;
            }
            if (b.knocksPlayerBack) {
                if (!overlapsRotatingHazard(p.p, b, playerHeight(p)))
                    return;
                touchingObstacle = true;
                if (!p.obstacleContact) {
                    bounceFromObstacle(p, b);
                    bouncedFromObstacle = true;
                }
                return;
            }
            if (!overlap(p.p, b, playerHeight(p)))
                return;
            if (b.pushesPlayer && std::abs(b.movementVelocity.x) > .05f) {
                const float pushVelocity = b.movementVelocity.x * stretchingObstaclePushMultiplier;
                p.v.x = pushVelocity > 0 ? std::max(p.v.x, pushVelocity) : std::min(p.v.x, pushVelocity);
                return;
            }
            if (axis < 2) {
                float center = axis == 0 ? b.p.x : b.p.z;
                float extent = (axis == 0 ? b.s.x : b.s.z) * .5f + radius;
                float face = center + (motion > 0 ? -extent : extent);
                // A side contact cannot block travel along the length of the wall.
                if ((motion > 0 && previous > face + .00001f) ||
                    (motion < 0 && previous < face - .00001f))
                    return;
                *pos = face;
            }
            if (axis == 2) {
                float surface = surfaceAt(b, p.p.z);
                if (motion < 0 && previous < surface - .00001f)
                    return;
                if (motion > 0 && previous + playerHeight(p) > surface - b.s.y + .00001f)
                    return;
                if (motion < 0) {
                    *pos = surface;
                    p.ground = true;
                    p.jumpArc = false;
                    p.lastWall = -1;

                    if (glm::dot(wish, wish) <= .1f && !p.sliding) {
                        p.v.x = 0.f;
                        p.v.z = 0.f;
                    }
                    if (index >= 0) {
                        p.furthest = std::max(p.furthest, index);
                        if (b.checkpoint)
                            p.checkpoint = std::max(p.checkpoint, index);
                    }
                } else
                    *pos = surface - b.s.y - playerHeight(p);
            }
            *vel = 0;
        };
        for (size_t i = 0; i < map.size(); ++i)
            resolve(map[i], int(i));
        if (bouncedFromObstacle)
            break;
        for (auto &b : walls)
            resolve(b, -1);
        if (bouncedFromObstacle)
            break;
        if (groundSlope)
            p.p.y = surfaceAt(*groundSlope, p.p.z);
    }
    if (!touchingObstacle)
        touchingObstacle = std::any_of(walls.begin(), walls.end(), [&](const Platform &b) {
            return overlapsRotatingHazard(p.p, b, playerHeight(p));
        });
    p.obstacleContact = touchingObstacle;
}
void respawn(Player &p, const std::vector<Platform> &m, ReturnReason reason) {
    int cp = p.checkpoint, furthest = p.furthest, falls = p.falls + (reason == ReturnReason::Fall);
    p = Player{};
    p.checkpoint = cp;
    p.furthest = furthest;
    p.falls = falls;
    float offset = std::clamp(m[cp].s.z * .5f - 1.f, 0.f, 4.f);
    p.p = {m[cp].p.x, top(m[cp]) + .02f, m[cp].p.z + offset};
}
