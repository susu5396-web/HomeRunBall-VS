#include "display/display.hpp"
#include "display/palette.hpp"
#include "game/game.hpp"
#include "game/records.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

#include "display/camera.hpp"

void Display::cursorPosition(double &cx, double &cy) const {
    glfwGetCursorPos(win, &cx, &cy);
    int ww, hh;
    glfwGetWindowSize(win, &ww, &hh);
    cx = cx / std::max(1, ww) * 1280;
    cy = cy / std::max(1, hh) * 800;
}

bool Display::button(float x, float y, float w, float h, const std::wstring &label) {
    double cx, cy;
    cursorPosition(cx, cy);
    bool hover = cx >= x && cx < x + w && cy >= y && cy < y + h;
    renderer.rect(x, y, w, h, hover ? Color{.97f, .22f, .24f} : cyan);
    text.draw(x + 22, y + 14, label, 20, paper);
    return hover;
}
void Display::drawSettings(Game &game, bool mouse, bool click) {
    renderer.rect(60, 170, 470, 325, paper, .97f);
    text.draw(96, 196, L"설정", 34);
    double cx, cy;
    cursorPosition(cx, cy);
    constexpr float left = 98, trackWidth = 392, y = 320;
    if (click && cx >= left - 8 && cx <= left + trackWidth + 8 && cy >= y - 16 && cy <= y + 20)
        draggingVolume = true;
    if (draggingVolume) {
        float fraction = std::clamp(static_cast<float>((cx - left) / trackWidth), 0.f, 1.f);
        game.settings.volume = std::round(fraction * 100.f) / 100.f;
        game.audio.setVolume(game.settings.volume);
        if (!mouse) {
            game.audio.preview();
            draggingVolume = false;
        }
    }
    float fill = trackWidth * game.settings.volume;
    text.draw(left, y - 44, L"효과음 음량", 21);
    text.draw(423, y - 44, std::to_wstring(std::lround(game.settings.volume * 100)) + L"%", 20, cyan);
    renderer.rect(left, y, trackWidth, 5, {.66f, .71f, .75f});
    renderer.rect(left, y, fill, 5, cyan);
    renderer.rect(left + fill - 5, y - 7, 10, 19, cyan);
    if (game.settingsSaveFailed)
        text.draw(96, 355, L"설정을 저장하지 못했습니다", 16, gold);
    if (button(96, 405, 398, 55, L"돌아가기    /    ESC") && click)
        game.settingsOpen = false;
}

void Display::drawHud(Game &game) {
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    renderer.camera(glm::mat4(1), hudProjection(), false);
    bool mouse = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS, click = mouse && !mouseWas;
    mouseWas = mouse;
    if (game.settingsOpen) {
        drawSettings(game, mouse, click);
        glDisable(GL_BLEND);
        return;
    }
    draggingVolume = false;
    if (game.state == State::Menu) {
        renderer.rect(0, 0, 1280, 800, paper, .35f);
        renderer.rect(60, 70, 510, 660, paper, .92f);
        renderer.rect(92, 110, 42, 4, cyan);
        text.draw(92, 142, L"HOMERUNBALL", 48);
        text.draw(96, 222, L"P A R K O U R", 25, cyan);
        text.draw(96, 293, L"달리고, 벽을 차고, 멀리 날아가세요.", 23);
        text.draw(96, 340, L"WHITE CITY  /  MOMENTUM COURSE", 17, {.36f, .43f, .51f});
        if (button(96, 402, 430, 60, L"게임 시작    →    ENTER") && click)
            game.start();
        text.draw(96, 494, L"WASD  이동     마우스  시점 회전", 18);
        text.draw(96, 532, L"SPACE  점프·벽차기    SHIFT  가속", 18);
        text.draw(96, 570, L"CTRL / C  슬라이딩 → SPACE  멀리뛰기", 18);
        text.draw(96, 608, L"R  복귀    ESC  일시정지    TAB  새 색상", 18);
        if (button(96, 650, 430, 55, L"조작 연습장    →    T") && click)
            game.start(true);
        if (button(930, 275, 290, 55, L"설정") && click)
            game.settingsOpen = true;
        renderer.rect(930, 70, 290, 180, paper, .88f);
        text.draw(956, 94, L"PERSONAL BEST", 15, cyan);
        text.draw(956, 125, game.records.empty() ? L"아직 기록 없음" : timeText(game.records.front()), 29);
        text.draw(956, 192, L"완주하면 기록이 저장됩니다", 15);
    } else {
        renderer.rect(28, 26, 255, 122, paper, .87f);
        text.draw(48, 42, game.practice ? L"조작 연습장" : L"HOMERUNBALL / WHITE CITY", 17, cyan);
        text.draw(48, 71, timeText(game.elapsed), 34);
        renderer.rect(28, 165, 255, 98, paper, .87f);
        if (game.practice) {
            text.draw(48, 179, L"좌측 벽차기   중앙 상자", 17);
            text.draw(48, 215, L"우측 허들   우측 뒤 구멍", 17);
        } else {
            auto checkpointCount = [&](int last) {
                return std::count_if(game.map.begin() + 1, game.map.begin() + last + 1,
                                     [](const Platform &p) { return p.checkpoint; });
            };
            int lastPlatform = int(game.map.size()) - 1;
            text.draw(48, 179,
                      L"체크포인트  " + std::to_wstring(checkpointCount(game.player.checkpoint)) + L" / " +
                          std::to_wstring(checkpointCount(lastPlatform)),
                      18);
            text.draw(48, 215,
                      L"낙하  " + std::to_wstring(game.player.falls) + L"     발판  " +
                          std::to_wstring(game.player.furthest + 1) + L" / " + std::to_wstring(game.map.size()),
                      16);
            renderer.rect(390, 33, 500, 5, {.19f, .25f, .34f});
            renderer.rect(390, 33, lastPlatform ? 500.f * game.player.furthest / lastPlatform : 500.f, 5, cyan);
        }
        if (game.state == State::Playing && game.elapsed < game.noticeUntil) {
            renderer.rect(498, 52, 284, 42, paper, .92f);
            text.draw(518, 60, game.checkpointNotice, 19, cyan);
        }
        text.draw(948, 35, L"모서리 앞에서 SPACE 새로 길게", 17);
        renderer.rect(220, 743, 840, 35, paper, .9f);
        text.draw(239, 749,
                  L"WASD 이동   SHIFT 가속   SPACE 점프·벽차기   CTRL / C 슬라이딩   R 복귀   ESC 메뉴", 15);
        renderer.rect(28, 285, 255, 118, paper, .92f);
        text.draw(48, 299, L"VELOCITY", 13, cyan);
        text.draw(48, 321, std::to_wstring(int(horizontalSpeed(game.player) * 3.6f)) + L"  km/h", 30);
        renderer.rect(48, 380, 210, 4, {.81f, .85f, .88f});
        renderer.rect(48, 380, 210 * horizontalSpeed(game.player) / maxSpeed, 4, cyan);
        std::wstring movement = game.player.climbing ? L"CLIMB / 모서리 오르기"
                                : game.player.wallFlash > 0 ? L"WALL KICK / 벽차기"
                                : game.player.sliding     ? L"SLIDE / 슬라이딩"
                                : game.player.wallId >= 0 ? L"WALL / SPACE로 도약"
                                : !game.player.ground     ? L"AIR / 관성 비행"
                                                          : L"RUN / 가속하여 도약";
        text.draw(48, 420, movement, 17, cyan);
        if (game.player.wallFlash > 0)
            text.draw(512, 640, L"WALL KICK  + MOMENTUM", 19, cyan);
        // Peripheral streaks intensify smoothly above running speed.
        float intensity = std::clamp((horizontalSpeed(game.player) - 11.f) / 16.f, 0.f, 1.f);
        if (game.state == State::Playing && intensity > 0) {
            std::vector<Vertex> streaks;
            for (int i = 0; i < 24; i++) {
                float angle = float(i) * 2 * glm::pi<float>() / 24;
                float phase = std::fmod(float(game.elapsed) * 1.7f + float(i) * .618f, 1.f);
                float r = .73f + phase * .25f;
                glm::vec3 direction{std::cos(angle)*730, std::sin(angle)*455, 0};
                glm::vec3 start = glm::vec3(640,400,0) + direction*r;
                glm::vec3 end = start + direction*(.08f*intensity);
                glm::vec3 offset = safeNormalize(glm::vec3(-direction.y,direction.x,0))*.75f;
                glm::vec4 tint(.40f,.52f,.62f,intensity*.27f*(1-phase));
                for (glm::vec3 point : {start-offset,end-offset,end+offset,start-offset,end+offset,start+offset})
                    streaks.push_back({point,{0,0,1},{},tint});
            }
            renderer.triangles(glm::mat4(1), streaks,{1,1,1});
        }
        if (game.state == State::Paused) {
            renderer.rect(0, 0, 1280, 800, paper, .7f);
            renderer.rect(410, 242, 460, 375, paper, .96f);
            text.draw(450, 278, L"잠깐 쉬어가기", 34);
            text.draw(450, 342, L"ESC를 눌러 계속 진행", 20, cyan);
            if (button(450, 396, 380, 55, L"처음부터 다시 시작  /  ENTER") && click)
                game.start(game.practice);
            if (button(450, 469, 380, 55, L"시작 화면으로") && click) {
                game.returnToMenu();
            }
            if (button(450, 542, 380, 55, L"설정") && click)
                game.settingsOpen = true;
        }
        if (game.state == State::Finish) {
            renderer.rect(0, 0, 1280, 800, paper, .74f);
            renderer.rect(385, 65, 510, 665, paper, .98f);
            text.draw(430, 96, L"COURSE COMPLETE", 20, cyan);
            text.draw(430, 142, L"완주 성공!", 42);
            text.draw(430, 218, L"내 기록  " + timeText(game.elapsed), 30, gold);
            text.draw(430, 264, game.result.comparison, 18, cyan);
            text.draw(430, 301, L"로컬 랭킹  /  TOP 5", 18, cyan);
            for (size_t i = 0; i < game.records.size(); i++)
                text.draw(435, 325 + float(i) * 43,
                          std::to_wstring(i + 1) + L"     " + timeText(game.records[i]), 23,
                          static_cast<int>(i) == game.result.row ? cyan : ink);
            if (!game.saveOK)
                text.draw(430, 548, L"기록 저장 실패: 폴더 권한을 확인하세요", 15, gold);
            if (button(430, 589, 420, 58, L"다시 도전    →    ENTER") && click)
                game.start();
            text.draw(430, 671, L"ESC  시작 화면으로", 17);
        }
    }
    glDisable(GL_BLEND);
}
