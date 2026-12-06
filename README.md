# HomeRunBall — Visual Studio 2026 / OpenGL 3.3 Core

## 실행

`HomeRunBall.slnx`를 Visual Studio Community 2026에서 연다. **x64 / Debug** 또는 **x64 / Release**를 선택하여 `HomeRunBall`을 시작 프로젝트로 빌드하고 F5로 실행한다. CMake 단계는 없다. 그래픽 드라이버가 OpenGL 3.3 Core를 지원해야 한다. 실행 작업 폴더는 프로젝트 루트로 설정되어 있으며 `shaders/vertex.glsl`, `shaders/fragment.glsl`을 실행 시 읽는다.

플레이 중 마우스를 움직이면 3인칭 카메라가 좌우·위아래로 회전한다. WASD 이동 방향은 카메라의 좌우 방향을 따른다. Esc로 일시정지하면 커서가 다시 보인다.

## 코드 구조

- `main.cpp`: GLFW 창, 입력 루프, GLEW 초기화, OpenGL 3.3 Core 컨텍스트.
- `src/game`: 원본 맵, 스테이지, 물리, 충돌, 기록, 게임 규칙. 수정하지 않음.
- `src/display/scene.cpp`, `avatar.cpp`, `hud.cpp`, `text.cpp`: 원본 장면, 캐릭터, UI, GDI 한글 텍스처. 수정하지 않음.
- `src/display/renderer.cpp`: 원본 `Renderer` 함수 시그니처를 유지하면서 VAO/VBO/EBO, `glDrawElements`, uniform 기반 그리기로 변환.
- `shaders`: Model/View/Projection, 방향광, 선형 안개, 정점 색상, 텍스처 처리.
- `src/audio`: 원본 XAudio2 효과음.
- `tests`: 원본 자체 테스트와 화면 스모크 테스트.
- `ensu`: 원본 맵 미리보기 코드와 셰이더. 자체 `main()`이 있으므로 게임 빌드에는 연결하지 않음. 게임 본체의 맵은 `src/game/world.cpp`에 있음.

## 라이브러리

`third_party`에는 빌드에 필요한 GLFW 3.4 헤더와 `glfw3.lib`, GLEW 2.3.1 헤더와 `glew32s.lib`, GLM 1.0.3 헤더가 상대 경로로 포함된다. GLM은 헤더 전용이다. GLEW는 정적 라이브러리이므로 `GLEW_STATIC` 정의가 필요하고 `glew32.dll`은 필요하지 않다. 추가 링크 항목은 `opengl32.lib`, `glfw3.lib`, `glew32s.lib`, `gdi32.lib`, `user32.lib`, `shell32.lib`, `ole32.lib`, `xaudio2.lib`이다. Windows SDK와 C++ 데스크톱 개발 워크로드의 MSVC v145가 필요하다.

## 검증

Visual Studio 설치가 완료되면 솔루션의 Debug/Release 각각 빌드한 다음 실행한다. 명령 인수 `--self-test`는 물리와 게임 상태 검사를, `--smoke-test`는 메뉴·주행·설정·완주 장면 170프레임을 검사하고 BMP 화면을 현재 작업 폴더에 쓴다. 일반 실행에서 Enter로 본 코스, T로 연습장, WASD 이동, Shift 가속, Space 점프, Ctrl/C 슬라이드, R 복귀, Esc 일시정지를 확인한다. 셰이더 파일을 찾지 못하거나 컴파일/링크가 실패하면 콘솔에 오류가 출력된다.

원본 CMake 프로젝트는 별도 폴더에 그대로 보존되어 있다.
