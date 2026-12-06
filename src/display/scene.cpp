#include "display/camera.hpp"
#include <glm/vec2.hpp>
#include "display/display.hpp"
#include "display/palette.hpp"
#include "game/game.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace {
// Draw one elevation in local coordinates, looking at its outward (+Z) face.
void facade(Renderer &renderer, const glm::mat4 &face, float span, float ceiling, int seed, Color litWindow) {
    std::vector<Vertex> vertices;
    auto panel = [&](float x, float y, float w, float h, float depth, Color tint) {
        glm::vec4 rgb(tint.r, tint.g, tint.b, 1);
        for (glm::vec3 p : {glm::vec3{x, y, depth}, glm::vec3{x + w, y, depth}, glm::vec3{x + w, y + h, depth}, glm::vec3{x, y, depth},
                    glm::vec3{x + w, y + h, depth}, glm::vec3{x, y + h, depth}})
            vertices.push_back({p, {0, 0, 1}, {}, rgb});
    };
    int bays = std::max(1, int(span / 3.1f));
    float pitch = span / bays;
    for (int floor = 0; ceiling - 3.f * floor > streetLevel + 3.f; ++floor) {
        float sill = ceiling - 2.45f - 3.f * floor;
        for (int bay = 0; bay < bays; ++bay) {
            float x = -span / 2 + (bay + .14f) * pitch, w = pitch * .72f;
            bool balcony = (bay + seed) % 3 == 0;
            Color glass = (bay + floor * 7 + seed) % 9 == 0 ? litWindow : Color{.065f, .13f, .23f};
            panel(x, sill, w, 1.63f, .018f, {.69f, .73f, .73f});
            panel(x + .08f, sill + .09f, w - .16f, 1.45f, .035f, glass);
            panel(x + w * .5f, sill + .08f, .06f, 1.48f, .05f, {.82f, .84f, .82f});
            if (balcony) {
                panel(x - .09f, sill - .12f, w + .18f, .51f, .24f, {.53f, .64f, .67f});
                panel(x - .09f, sill + .39f, w + .18f, .09f, .25f, {.9f, .88f, .81f});
            }
        }
    }
    renderer.triangles(face, vertices, {1, 1, 1});
}

void apartment(Renderer &renderer, const glm::mat4 &parent, glm::vec3 center, glm::vec3 size, int seed, glm::vec3 eye, Color litWindow) {
    renderer.box(parent, center, size, {.98f, .98f, .98f});
    if (glm::distance(glm::vec2(eye.x, eye.z), glm::vec2(center.x, center.z)) > 145.f)
        return;
    float ceiling = center.y + size.y / 2;
    for (int side = 0; side < 4; ++side) {
        bool across = side % 2 != 0;
        float sign = side < 2 ? 1.f : -1.f;
        float offset = across ? eye.x - center.x : eye.z - center.z;
        float depth = across ? size.x : size.z;
        if (sign * offset <= depth / 2)
            continue;
        glm::mat4 face = glm::translate(parent, glm::vec3(center.x, 0, center.z));
        face = glm::rotate(face, glm::radians(90.f * side), glm::vec3(0, 1, 0));
        face = glm::translate(face, glm::vec3(0, 0, depth / 2));
        facade(renderer, face, across ? size.z : size.x, ceiling, seed, litWindow);
    }
}

void drawStreets(Renderer &renderer, const glm::mat4 &world) {
    renderer.box(world, {0, streetLevel - .22f, -260}, {160, .4f, 570}, {.50f, .55f, .51f});
    for (int row = 0; row < 27; ++row) {
        float z = 12.f - 20.f * row;
        float roadZ = z - 10;
        renderer.box(world, {0, streetLevel, roadZ}, {150, .06f, 5}, {.29f, .33f, .35f});
        for (int lane = -8; lane <= 8; ++lane)
            renderer.box(world, {lane * 8.f, streetLevel + .045f, roadZ}, {3.f, .02f, .12f}, {.85f, .80f, .62f});
    }
}

void drawCourseObstacles(Renderer &renderer, const glm::mat4 &world, float time,
                         unsigned woodTexture, unsigned redTexture, unsigned rubberTexture) {
    const Color jumpColor{.95f, .55f, .15f};
    const Color rotateColor{.85f, .25f, .25f};
    const Color stretchColor{.40f, .65f, .85f};
    for (const auto &obstacle : courseObstacles()) {
        // Each obstacle gets its own material highlight and a soft local warning light.
        const bool moving = obstacle.type == CourseObstacleType::Rotating ||
                            obstacle.type == CourseObstacleType::Stretching;
        renderer.specularStrength = moving ? .32f : .10f;
        renderer.shininess = moving ? 48.f : 18.f;
        renderer.accentLightPosition = obstacle.p + glm::vec3(0.f, 2.5f, 1.5f);
        renderer.accentLightColor = obstacle.type == CourseObstacleType::Rotating
                                        ? glm::vec3(.25f, .06f, .05f)
                                        : obstacle.type == CourseObstacleType::Stretching
                                              ? glm::vec3(.05f, .11f, .17f)
                                              : glm::vec3(.13f, .09f, .05f);
        if (obstacle.type == CourseObstacleType::JumpSlide) {
            const float span = obstacle.s.x - .4f;
            const float offset = span / 2.f - .25f;
            for (float side : {-1.f, 1.f})
                renderer.box(world, {obstacle.p.x + side * offset, .4f, obstacle.p.z}, {.5f, .8f, .6f},
                             jumpColor, woodTexture, -2);
            renderer.box(world, {obstacle.p.x, 1.f, obstacle.p.z}, {span, .4f, .6f},
                         jumpColor, woodTexture, -2);
        } else if (obstacle.type == CourseObstacleType::SlideTunnel) {
            const float sideX = obstacle.s.x / 2.f - .35f;
            // 세 개의 긴 직육면체로 낮은 환기 덕트 통로를 만든다.
            for (float side : {-1.f, 1.f})
                renderer.box(world, {obstacle.p.x + side * sideX, .425f, obstacle.p.z},
                             {.5f, .85f, obstacle.s.z}, {.34f, .45f, .61f}, woodTexture, -2);
            renderer.box(world, {obstacle.p.x, (slideTunnelBottom + slideTunnelTop) / 2.f, obstacle.p.z},
                         {obstacle.s.x - .2f, slideTunnelTop - slideTunnelBottom, obstacle.s.z},
                         jumpColor, woodTexture, -2);
        } else if (obstacle.type == CourseObstacleType::Rotating) {
            const float angle = glm::radians(time * obstacle.speed + obstacle.phase);
            renderer.box(world, {obstacle.p.x, .6f, obstacle.p.z}, {.7f, 1.2f, .7f}, {.35f, .35f, .4f}, redTexture, -2);
            glm::mat4 pivot = glm::translate(world, {obstacle.p.x, 0, obstacle.p.z});
            pivot = glm::rotate(pivot, angle, {0, 1, 0});
            renderer.box(pivot, {rotatingBarLength * .5f, .6f, 0},
                         {rotatingBarLength, .6f, .5f}, rotateColor, redTexture, -2);
        } else {
            const float wallX = obstacle.p.x + obstacle.side * (obstacle.s.x / 2.f + .75f);
            const float fixedX = wallX - obstacle.side * .25f;
            const float ratio = (std::sin(time * obstacle.speed + obstacle.phase) + 1.f) / 2.f;
            const float span = .5f + obstacle.s.x * ratio;
            renderer.box(world, {fixedX - obstacle.side * span / 2.f, 2.f, obstacle.p.z},
                         {span, 4.f, obstacle.s.z + 2.f}, stretchColor, rubberTexture, -2);
        }
    }
    renderer.specularStrength = 0.f;
    renderer.accentLightColor = glm::vec3(0.f);
}
void drawCheckpointFlag(Renderer &renderer, const glm::mat4 &world,
                        const Platform &marker, float time) {
    const float x = marker.p.x, z = marker.p.z;
    const float base = top(marker);
    renderer.box(world, {x, base + 1.35f, z}, {.09f, 2.7f, .09f}, {.46f, .52f, .57f});
    renderer.box(world, {x, base + 2.72f, z}, {.16f, .10f, .16f}, {.73f, .76f, .77f});
    // A small cloth grid bends away from the pole as time advances.
    constexpr int columns = 12, rows = 3;
    std::vector<Vertex> cloth;
    cloth.reserve(columns * rows * 6);
    auto point = [&](int column, int row) {
        const float u = float(column) / columns;
        const float v = float(row) / rows;
        const float wave = .11f * u * std::sin(time * 3.2f - u * 6.f + v * 1.3f);
        Vertex vertex;
        vertex.position = {x + .05f + 1.4f * u, base + 2.50f - .85f * v, z + wave};
        vertex.normal = {0, 0, 1};
        vertex.uv = {u, v};
        vertex.color = v < .34f ? glm::vec4(.95f, .80f, .54f, 1.f)
                                 : glm::vec4(.87f, .62f, .32f, 1.f);
        return vertex;
    };
    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column) {
            Vertex a = point(column, row), b = point(column + 1, row);
            Vertex c = point(column + 1, row + 1), d = point(column, row + 1);
            cloth.insert(cloth.end(), {a, b, c, a, c, d});
        }
    renderer.triangles(world, cloth, {1, 1, 1});
}

} // namespace

void Display::drawWorld(const Game &game) {
    const glm::mat4 world(1.f);
    if (!wallTexture) wallTexture = renderer.loadTexture(L"textures/wall_sky.png");
    if (!floorTexture) floorTexture = renderer.loadTexture(L"textures/platform_stone.png", true);
    if (!woodTexture) woodTexture = renderer.loadTexture(L"textures/obstacle_wood_smooth.png", true);
    if (!redTexture) redTexture = renderer.loadTexture(L"textures/obstacle_red.png", true);
    if (!rubberTexture) rubberTexture = renderer.loadTexture(L"textures/obstacle_rubber.png", true);
    glEnable(GL_DEPTH_TEST);
    glm::vec3 eye{0, 24, 24}, target{0, 1, -32};
    glm::vec3 pivot = game.player.p + glm::vec3{0, std::min(game.cameraHeight * .78f, game.player.crouched ? .48f : .78f), 0};
    if (game.state != State::Menu) {
        CameraView view = shoulderView(pivot, game.yaw, game.pitch, game.map, game.walls);
        eye = view.eye;
        target = eye + view.direction;
    }
    glm::mat4 view = glm::lookAt(eye, target, glm::vec3(0, 1, 0));
    glm::mat4 projection = worldProjection(game.cameraFov, width, height);
    renderer.camera(view, projection, true);
    if (game.practice)
        renderer.box(world, {0, -25, -130}, {240, .5f, 420}, {.86f, .90f, .93f});
    else
        drawStreets(renderer, world);
    const Color accent = game.playerColor;
    for (auto &b : game.walls) {
        if (b.courseObstacle)
            continue;
        if (b.apartmentSeed >= 0) {
            apartment(renderer, world, b.p, b.s, b.apartmentSeed, eye, accent);
            continue;
        }
        if (b.isRooftopUnit) {
            renderer.box(world, b.p, b.s, {.63f, .69f, .70f});
            continue;
        }
        const glm::mat4 platform = slopeTransform(b);
        const bool goalMarker = !game.practice && !b.wall && b.p.z == game.map.back().p.z;
        const bool checkpointMarker = !game.practice && !b.wall && !goalMarker &&
            std::any_of(game.map.begin(), game.map.end(), [&](const Platform &tile) {
                return tile.checkpoint && std::abs(tile.p.z - b.p.z) < .01f;
            });
        renderer.box(platform, b.p, b.s,
                     b.wall ? Color{.68f, .80f, .86f} : goalMarker ? Color{.95f, .72f, .25f}
                                                                : Color{1.f, 1.f, 1.f},
                     b.wall ? wallTexture : checkpointMarker ? floorTexture : 0,
                     b.wall ? (eye.x >= b.p.x ? 0 : 1) : checkpointMarker ? -2 : -1);
        if (checkpointMarker) {
            drawCheckpointFlag(renderer, platform, b, static_cast<float>(game.elapsed));
        }
        if (b.wall) {
            for (float side : {-1.f, 1.f}) {
                float face = b.p.x + side * (b.s.x / 2 + .015f);
                renderer.box(platform, {face, b.p.y, b.p.z}, {.03f, .35f, b.s.z}, accent);
            }
            renderer.box(platform, {b.p.x, top(b) + .04f, b.p.z}, {b.s.x + .1f, .08f, b.s.z}, {.66f, .79f, .86f});
        }
    }
    for (size_t i = 0; i < game.map.size(); i++) {
        auto &b = game.map[i];
        const glm::mat4 platform = slopeTransform(b);
        const bool goal = !game.practice && i + 1 == game.map.size();
        // Use the same stone material on the top and every side of the platform.
        renderer.box(platform, b.p, b.s, {1, 1, 1}, floorTexture, -2);
        if (goal || b.checkpoint) {
            // Keep checkpoints and the finish visible without covering the stone surface.
            const Color rim = goal ? Color{.90f, .66f, .22f} : Color{.76f, .65f, .42f};
            for (float side : {-1.f, 1.f}) {
                renderer.box(platform, {b.p.x + side * (b.s.x / 2 - .035f), top(b) + .015f, b.p.z},
                             {.07f, .03f, b.s.z}, rim);
                renderer.box(platform, {b.p.x, top(b) + .015f, b.p.z + side * (b.s.z / 2 - .035f)},
                             {b.s.x, .03f, .07f}, rim);
            }
        }
        renderer.lighting = false;
        renderer.box(platform, {b.p.x, top(b) - .18f, b.p.z}, {b.s.x + .015f, .09f, b.s.z + .015f}, accent);
        // Direction markers on the landing surface.
        if (!game.practice && i + 1 < game.map.size()) {
            glm::vec3 delta = game.map[i + 1].p - b.p;
            glm::vec3 d = safeNormalize({delta.x, 0, delta.z}), s = glm::cross(d, {0, 1, 0});
            glm::vec3 c{b.p.x, top(b) + .058f, b.p.z};
            glm::vec3 a = c + d * .6f, bb = c - d * .35f + s * .35f, cc = c - d * .35f - s * .35f;
            renderer.triangles(platform, {{a}, {bb}, {cc}}, accent);
        }
        renderer.lighting = true;
    }
    if (!game.practice)
        drawCourseObstacles(renderer, world, static_cast<float>(game.elapsed),
                            woodTexture, redTexture, rubberTexture);
    // A soft contact marker helps judge the landing position.
    for (auto &b : game.map)
        if (game.player.p.y >= surfaceAt(b, game.player.p.z) - .02f &&
            std::abs(game.player.p.x - b.p.x) < b.s.x / 2 && std::abs(game.player.p.z - b.p.z) < b.s.z / 2) {
            renderer.lighting = false;
            const glm::mat4 platform = slopeTransform(b);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            std::vector<Vertex> shadow;
            glm::vec3 center{game.player.p.x, top(b) + .065f, game.player.p.z};
            glm::vec3 previous = center + glm::vec3(.45f, 0, 0);
            for (int n = 1; n <= 32; ++n) {
                float angle = n * 2 * glm::pi<float>() / 32;
                glm::vec3 next = center + glm::vec3(std::cos(angle) * .45f, 0, std::sin(angle) * .45f);
                shadow.insert(shadow.end(), {{center}, {previous}, {next}});
                previous = next;
            }
            renderer.triangles(platform, shadow, {.02f, .04f, .08f}, .28f);
            glDisable(GL_BLEND);
            renderer.lighting = true;
        }
    if (glm::dot(eye - pivot, eye - pivot) < .65f * .65f)
        return;
    drawAvatar(game);
}
