#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <GL/glm/glm.hpp>
#include <GL/glm/gtc/matrix_transform.hpp>
#include <GL/glm/gtc/type_ptr.hpp>
#include "display/camera_settings.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <cmath>

using namespace std;

GLuint VAO, VBO, EBO;
GLuint shaderProgram;
constexpr float cameraZ = cameraSettings::previewStartZ;

float stage1TileWidth = 11.0f;
float stage1TileLength = 6.0f;

float stage2TileWidth = 10.0f;
float stage2TileLength = 5.0f;

float stage3TileWidth = 9.0f;
float stage3TileLength = 4.5f;

float stage4TileWidth = 8.0f;
float stage4TileLength = 4.0f;

float tileHeight = 1.0f;

float wallThickness = 0.5f;
float wallHeight = 4.0f;
float wallGap = 0.5f;
float wallExtraLength = 2.0f;

float slideSpace = 0.8f;
float obstacleBarHeight = 0.4f;
float obstaclePillarWidth = 0.5f;
float obstacleDepth = 0.6f;
float obstacleSideGap = 0.2f;

float rotateBarLength = 4.2f;
float rotateBarHeight = 0.6f;
float rotateBarThickness = 0.5f;
float rotateBarY = 0.6f;

float stretchMinWidth = 0.5f;

glm::vec3 jumpSlideColor(0.95f, 0.55f, 0.15f);
glm::vec3 rotateColor(0.85f, 0.25f, 0.25f);
glm::vec3 stretchColor(0.40f, 0.65f, 0.85f);

float vertices[] = {

    -0.5f, -0.5f, -0.5f,
     0.5f, -0.5f, -0.5f,
     0.5f,  0.5f, -0.5f,
    -0.5f,  0.5f, -0.5f,

    -0.5f, -0.5f,  0.5f,
     0.5f, -0.5f,  0.5f,
     0.5f,  0.5f,  0.5f,
    -0.5f,  0.5f,  0.5f
};

unsigned int indices[] = {

    0, 2, 1, 0, 3, 2,
    4, 5, 6, 4, 6, 7,
    0, 4, 7, 0, 7, 3,
    1, 2, 6, 1, 6, 5,
    3, 7, 6, 3, 6, 2,
    0, 1, 5, 0, 5, 4
};

string readShader(const char* path)
{
    ifstream file(path);

    if (!file)
    {
        cout << "Cannot open " << path << endl;
        return "";
    }

    stringstream buffer;

    buffer << file.rdbuf();

    return buffer.str();
}

void initShader()
{
    string vertexCode = readShader("vertex.glsl");
    string fragmentCode = readShader("fragment.glsl");

    const char* vCode = vertexCode.c_str();
    const char* fCode = fragmentCode.c_str();

    GLuint vertexShader =
        glCreateShader(GL_VERTEX_SHADER);

    glShaderSource(vertexShader, 1, &vCode, nullptr);
    glCompileShader(vertexShader);

    GLuint fragmentShader =
        glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(fragmentShader, 1, &fCode, nullptr);
    glCompileShader(fragmentShader);

    shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);

    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

void initBuffer()
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        sizeof(indices),
        indices,
        GL_STATIC_DRAW);

    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        3 * sizeof(float), nullptr);

    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
}

void drawCube(
    glm::vec3 position,
    glm::vec3 size,
    glm::vec3 color,
    bool wall = false,
    float angleY = 0.0f)
{
    glm::mat4 model(1.0f);

    model = glm::translate(model, position);

    model = glm::rotate(
        model,
        glm::radians(angleY),
        glm::vec3(0, 1, 0));

    if (wall)
    {
        model = glm::rotate(
            model,
            glm::radians(90.0f),
            glm::vec3(0, 0, 1));
    }

    model = glm::scale(model, size);

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "model"),
        1, GL_FALSE, glm::value_ptr(model));

    glUniform3f(
        glGetUniformLocation(shaderProgram, "objectColor"),
        color.r, color.g, color.b);

    glBindVertexArray(VAO);

    glDrawElements(
        GL_TRIANGLES,
        36,
        GL_UNSIGNED_INT,
        nullptr);
}

void drawSmallTile(
    float x, float z,
    float width, float length)
{
    glm::vec3 tileColor(0.92f, 0.95f, 0.98f);

    drawCube(
        { x, -tileHeight / 2.0f, z },
        { width, tileHeight, length },
        tileColor);
}

void drawLargeTile(
    float x, float z,
    float width, float length)
{
    glm::vec3 largeColor(0.82f, 0.87f, 0.95f);

    drawCube(
        { x, -tileHeight / 2.0f, z },
        { width, tileHeight, length },
        largeColor);
}

void drawCheckpoint(
    float x, float z,
    float width, float length)
{
    glm::vec3 checkpointColor(0.95f, 0.84f, 0.58f);

    drawCube(
        { x, -tileHeight / 2.0f, z },
        { width, tileHeight, length },
        checkpointColor);

    drawCube(
        { x - width / 2.0f + 2.0f, 1.0f, z },
        { 2.0f, 2.0f, 2.0f },
        checkpointColor);
}

void drawGoal(
    float x, float z,
    float width, float length)
{
    glm::vec3 goalColor(0.95f, 0.72f, 0.25f);

    drawCube(
        { x, -tileHeight / 2.0f, z },
        { width, tileHeight, length },
        goalColor);

    drawCube(
        { x - width / 2.0f + 2.0f, 1.0f, z },
        { 2.0f, 2.0f, 2.0f },
        goalColor);
}

void drawTileWall(
    float tileX, float tileZ,
    float width, float length,
    int side)
{
    glm::vec3 wallColor(0.34f, 0.45f, 0.61f);

    float offset =
        width / 2.0f
        + wallGap
        + wallThickness / 2.0f;

    float wallX = tileX + side * offset;

    float wallLength = length + wallExtraLength;

    drawCube(
        { wallX, wallHeight / 2.0f, tileZ },
        { wallHeight, wallThickness, wallLength },
        wallColor,
        true);
}

void drawTileWithWall(
    float x, float z,
    float width, float length,
    int side)
{
    drawSmallTile(x, z, width, length);

    drawTileWall(x, z, width, length, side);
}

void drawJumpSlideObstacle(
    float x, float z,
    float width)
{
    float obstacleWidth =
        width - obstacleSideGap * 2.0f;

    float pillarOffset =
        obstacleWidth / 2.0f
        - obstaclePillarWidth / 2.0f;

    drawCube(
        {
            x - pillarOffset,
            slideSpace / 2.0f,
            z
        },
        {
            obstaclePillarWidth,
            slideSpace,
            obstacleDepth
        },
        jumpSlideColor);

    drawCube(
        {
            x + pillarOffset,
            slideSpace / 2.0f,
            z
        },
        {
            obstaclePillarWidth,
            slideSpace,
            obstacleDepth
        },
        jumpSlideColor);

    drawCube(
        {
            x,
            slideSpace + obstacleBarHeight / 2.0f,
            z
        },
        {
            obstacleWidth,
            obstacleBarHeight,
            obstacleDepth
        },
        jumpSlideColor);
}

void drawRotateObstacle(
    float pivotX,
    float pivotZ,
    float speed,
    float startAngle)
{
    float time = (float)glfwGetTime();

    float angle = time * speed + startAngle;

    float radian = glm::radians(angle);

    float centerX =
        pivotX + cos(radian) * rotateBarLength / 2.0f;

    float centerZ =
        pivotZ - sin(radian) * rotateBarLength / 2.0f;

    drawCube(
        {
            pivotX,
            0.6f,
            pivotZ
        },
        {
            0.7f,
            1.2f,
            0.7f
        },
        glm::vec3(0.35f, 0.35f, 0.40f));

    drawCube(
        {
            centerX,
            rotateBarY,
            centerZ
        },
        {
            rotateBarLength,
            rotateBarHeight,
            rotateBarThickness
        },
        rotateColor,
        false,
        angle);
}

void drawStretchObstacle(
    float tileX,
    float tileZ,
    float width,
    float length,
    int side,
    float speed,
    float phase)
{
    float time = (float)glfwGetTime();

    float wallX =
        tileX + side *
        (
            width / 2.0f
            + wallGap
            + wallThickness / 2.0f
        );

    float fixedX =
        wallX - side * wallThickness / 2.0f;

    float maxWidth = width + wallGap;

    float ratio =
        (sin(time * speed + phase) + 1.0f) / 2.0f;

    float currentWidth =
        stretchMinWidth
        + (maxWidth - stretchMinWidth) * ratio;

    float centerX =
        fixedX - side * currentWidth / 2.0f;

    float obstacleLength =
        length + wallExtraLength;

    drawCube(
        {
            centerX,
            wallHeight / 2.0f,
            tileZ
        },
        {
            currentWidth,
            wallHeight,
            obstacleLength
        },
        stretchColor);
}

void drawStage1()
{
    float w = stage1TileWidth;
    float l = stage1TileLength;

    drawLargeTile(0, 0, 14, 10);

    drawTileWithWall(1, -11, w, l, -1);

    drawTileWithWall(-1, -20, w, l, 1);
    drawJumpSlideObstacle(-1, -20, w);

    drawTileWithWall(1, -29, w, l, -1);

    drawLargeTile(0, -42, 14, 10);
    drawJumpSlideObstacle(0, -42, 14);

    drawTileWithWall(-1, -54, w, l, -1);

    drawTileWithWall(1, -63, w, l, 1);
    drawJumpSlideObstacle(1, -63, w);

    drawCheckpoint(0, -77, 14, 14);
}

void drawStage2()
{
    float w = stage2TileWidth;
    float l = stage2TileLength;

    drawTileWithWall(1, -90, w, l, -1);
    drawTileWithWall(-1, -98, w, l, 1);

    drawTileWithWall(2, -106, w, l, -1);
    drawJumpSlideObstacle(2, -106, w);

    drawTileWithWall(-1, -114, w, l, 1);

    drawLargeTile(0, -126, 14, 10);
    drawRotateObstacle(0, -126, 55.0f, 0.0f);

    drawTileWithWall(-2, -138, w, l, -1);
    drawTileWithWall(1, -146, w, l, 1);

    drawTileWithWall(-1, -154, w, l, -1);
    drawJumpSlideObstacle(-1, -154, w);

    drawLargeTile(0, -166, 14, 10);
    drawRotateObstacle(0, -166, -65.0f, 90.0f);

    drawTileWithWall(2, -178, w, l, 1);
    drawTileWithWall(-2, -186, w, l, -1);

    drawCheckpoint(0, -200, 14, 14);
}

void drawStage3()
{
    float w = stage3TileWidth;
    float l = stage3TileLength;

    drawTileWithWall(-2, -213, w, l, -1);

    drawTileWithWall(3, -222, w, l, 1);

    drawStretchObstacle(
        3, -222, w, l,
        1, 1.5f, 0.0f);

    drawTileWithWall(-3, -231, w, l, -1);
    drawTileWithWall(2, -240, w, l, 1);

    drawLargeTile(0, -252, 14, 10);
    drawRotateObstacle(0, -252, 75.0f, 45.0f);

    drawTileWithWall(-3, -264, w, l, -1);

    drawTileWithWall(3, -273, w, l, 1);
    drawJumpSlideObstacle(3, -273, w);

    drawTileWithWall(1, -282, w, l, 1);
    drawTileWithWall(-3, -291, w, l, -1);

    drawLargeTile(0, -303, 14, 10);
    drawRotateObstacle(0, -303, -85.0f, 90.0f);

    drawTileWithWall(3, -315, w, l, 1);

    drawTileWithWall(-3, -324, w, l, -1);

    drawStretchObstacle(
        -3, -324, w, l,
        -1, 1.7f, 3.14f);

    drawTileWithWall(2, -333, w, l, 1);

    drawCheckpoint(0, -347, 14, 14);
}

void drawStage4()
{
    float w = stage4TileWidth;
    float l = stage4TileLength;

    drawTileWithWall(-3, -359.5f, w, l, -1);

    drawTileWithWall(4, -368.0f, w, l, 1);
    drawJumpSlideObstacle(4, -368.0f, w);

    drawTileWithWall(-4, -376.5f, w, l, -1);
    drawTileWithWall(3, -385.0f, w, l, 1);

    drawLargeTile(0, -396.5f, 14, 10);
    drawRotateObstacle(0, -396.5f, 100.0f, 0.0f);

    drawTileWithWall(-4, -408.0f, w, l, -1);

    drawTileWithWall(4, -416.5f, w, l, 1);

    drawStretchObstacle(
        4, -416.5f, w, l,
        1, 2.0f, 0.0f);

    drawTileWithWall(-4, -425.0f, w, l, -1);

    drawTileWithWall(2, -433.5f, w, l, 1);
    drawJumpSlideObstacle(2, -433.5f, w);

    drawLargeTile(0, -445.0f, 14, 10);

    drawTileWithWall(4, -456.5f, w, l, 1);

    drawTileWithWall(-4, -465.0f, w, l, -1);

    drawStretchObstacle(
        -4, -465.0f, w, l,
        -1, 2.3f, 3.14f);

    drawTileWithWall(-3, -473.5f, w, l, -1);

    drawLargeTile(0, -485.0f, 14, 10);
    drawRotateObstacle(0, -485.0f, -120.0f, 90.0f);

    drawTileWithWall(-4, -496.5f, w, l, -1);
    drawTileWithWall(4, -505.0f, w, l, 1);

    drawGoal(0, -517.5f, 14, 14);
}

void drawStage()
{
    drawStage1();
    drawStage2();
    drawStage3();
    drawStage4();
}

void drawScene(GLFWwindow* window)
{
    int width, height;

    glfwGetFramebufferSize(window, &width, &height);

    if (width == 0 || height == 0)
        return;

    glViewport(0, 0, width, height);

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT);

    glUseProgram(shaderProgram);

    glm::mat4 view = glm::lookAt(
        glm::vec3(0, cameraSettings::previewOffset, cameraZ + cameraSettings::previewOffset),
        glm::vec3(0, 0, cameraZ),
        glm::vec3(0, 1, 0));

    glm::mat4 projection = glm::perspective(
        glm::radians(cameraSettings::fieldOfViewDegrees),
        cameraSettings::aspectRatio(width, height),
        0.1f,
        1500.0f);

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "view"),
        1, GL_FALSE, glm::value_ptr(view));

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "projection"),
        1, GL_FALSE, glm::value_ptr(projection));

    drawStage();
}

int main()
{
    if (!glfwInit())
        return 1;

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MAJOR, 3);

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MINOR, 3);

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        1280, 800,
        "Map Preview | ESC: exit",
        nullptr, nullptr);

    if (!window)
    {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK)
    {
        cout << "GLEW initialization failed" << endl;

        glfwDestroyWindow(window);
        glfwTerminate();

        return 1;
    }

    initShader();
    initBuffer();

    glEnable(GL_DEPTH_TEST);

    glClearColor(
        0.80f,
        0.89f,
        0.96f,
        1.0f);

    glfwSwapInterval(1);

    while (!glfwWindowShouldClose(window))
    {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE)
            == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(
                window, GLFW_TRUE);
        }

        drawScene(window);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteBuffers(1, &EBO);
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);

    glDeleteProgram(shaderProgram);

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
