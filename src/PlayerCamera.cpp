#include "PlayerCamera.h"
#include "Audio.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>

// settings

const glm::vec3 WORLD_UP = glm::vec3(0.0f, 1.0f, 0.0f);

const float MOVE_SPEED        = 2.0f;   // units per second
const float SPRINT_MULTIPLIER = 2.0f;   // hold shift to run
const float ARROW_TURN_SPEED  = 90.0f;  // degrees per second
const float MOUSE_SENSITIVITY = 0.1f;

const float START_FOV               = 45.0f;
const float START_PITCH             = -10.0f;
const float START_ORTHO_HALF_HEIGHT = 4.5f;
const float NEAR_PLANE              = 0.05f;
const float FAR_PLANE               = 100.0f;

const float PLAYER_SCALE      = 0.85f;  // model is 2 units tall after loading
const float PLAYER_EYE_HEIGHT = 1.55f;  // eyes above the feet
const float PLAYER_RADIUS     = 0.3f;   // keeps the body away from the walls
const float PLAYER_MODEL_TURN = 90.0f;  // model faces +z; use -90 if it walks backwards

const float THIRD_PERSON_DISTANCE = 2.5f;
const float THIRD_PERSON_HEIGHT   = 0.6f;

const float FIXED_VIEW_DISTANCE = 20.0f;  // how far the top/front/side cameras sit

// everything the camera needs to know about one scene
struct SceneInfo {
    float     floorY;
    float     minX, maxX, minZ, maxZ;  // area the player can walk in
    glm::vec3 center;                  // middle of the room
    float     roomHalfSize;            // half the room width
    glm::vec3 spawn;                   // where the player starts
    float     spawnYaw;
};

//req: boundaries for both scenes
SceneInfo g_scenes[2] = {
    // scene 1: the study
    { -0.65f, -3.5f, 3.5f, -3.3f, 3.5f,
      glm::vec3(0.0f, 0.5f, 0.0f), 4.0f,
      glm::vec3(2.5f, -0.65f, 2.5f), -135.0f },

    // scene 2: the bedroom (8 x 8 m, same floor height as the study)
    { -0.65f, -3.9f, 3.9f, -3.9f, 3.9f,
      glm::vec3(0.0f, 0.5f, 0.0f), 4.0f,
      glm::vec3(0.0f, -0.65f, 3.2f), -90.0f },
};

// state

int       g_currentScene = 1;
glm::vec3 g_playerPos    = g_scenes[0].spawn;
float     g_playerYaw    = g_scenes[0].spawnYaw;
float     g_pitch        = START_PITCH;
bool      g_thirdPerson  = false;
ViewMode  g_viewMode     = VIEW_NORMAL;

float g_fov             = START_FOV;
float g_orthoHalfHeight = START_ORTHO_HALF_HEIGHT;

bool   g_mouseLookActive = false;
bool   g_firstMouse      = true;
double g_lastMouseX      = 0.0;
double g_lastMouseY      = 0.0;

// helpers

SceneInfo& currentScene()
{
    return g_scenes[g_currentScene - 1];
}

// flat direction the player walks in (no up / down)
glm::vec3 getWalkFront()
{
    float yawRad = glm::radians(g_playerYaw);
    return glm::normalize(glm::vec3(std::cos(yawRad), 0.0f, std::sin(yawRad)));
}

// camera look direction
glm::vec3 getLookFront(float yaw, float pitch)
{
    float yawRad   = glm::radians(yaw);
    float pitchRad = glm::radians(pitch);

    glm::vec3 front;
    front.x = std::cos(yawRad) * std::cos(pitchRad);
    front.y = std::sin(pitchRad);
    front.z = std::sin(yawRad) * std::cos(pitchRad);
    return glm::normalize(front);
}

void clampPitch()
{
    if (g_pitch > 89.0f)  g_pitch = 89.0f;
    if (g_pitch < -89.0f) g_pitch = -89.0f;
}

//req: keep the player inside the scene boundaries
void keepPlayerInside()
{
    SceneInfo& scene = currentScene();

    g_playerPos.x = glm::clamp(g_playerPos.x, scene.minX + PLAYER_RADIUS, scene.maxX - PLAYER_RADIUS);
    g_playerPos.z = glm::clamp(g_playerPos.z, scene.minZ + PLAYER_RADIUS, scene.maxZ - PLAYER_RADIUS);
    g_playerPos.y = scene.floorY;
}

//req: return to normal navigation
void returnToNormalView()
{
    g_viewMode        = VIEW_NORMAL;
    g_fov             = START_FOV;
    g_orthoHalfHeight = START_ORTHO_HALF_HEIGHT;
    std::cout << "View: normal navigation" << std::endl;
}

//req: switch view with the top / front / side / perspective buttons
void setViewMode(ViewMode mode)
{
    //req: perspective button toggles first and third person
    if (mode == VIEW_PERSPECTIVE) {
        returnToNormalView();
        g_thirdPerson = !g_thirdPerson;
        playSound(SND_VIEW);
        std::cout << (g_thirdPerson ? "Third person" : "First person") << std::endl;
        return;
    }

    // pressing the same view again goes back to normal
    if (g_viewMode == mode || mode == VIEW_NORMAL) {
        returnToNormalView();
        return;
    }

    g_viewMode        = mode;
    g_orthoHalfHeight = START_ORTHO_HALF_HEIGHT;
    g_mouseLookActive = false;

    playSound(SND_VIEW); //req: camera view sound effect
    const char* names[] = { "normal", "top", "front", "side", "perspective" };
    std::cout << "View: " << names[mode] << std::endl;
}

//req: switch scenes at any time
void switchScene()
{
    g_currentScene = (g_currentScene == 1) ? 2 : 1;

    SceneInfo& scene = currentScene();
    g_playerPos = scene.spawn;
    g_playerYaw = scene.spawnYaw;
    g_pitch     = START_PITCH;
    returnToNormalView();
    playSound(SND_SCENE); //req: scene switch sound effect

    std::cout << "Scene " << g_currentScene << std::endl;
}

// input callbacks

void mouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/)
{
    // left click: view buttons
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double x, y;
        glfwGetCursorPos(window, &x, &y);
        clickViewButton(x, y);
        return;
    }

    //req: hold right mouse to look around
    if (button != GLFW_MOUSE_BUTTON_RIGHT) return;

    if (action == GLFW_PRESS && g_viewMode == VIEW_NORMAL) {
        g_mouseLookActive = true;
        g_firstMouse = true;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }
    else if (action == GLFW_RELEASE) {
        g_mouseLookActive = false;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }
}

void cursorPosCallback(GLFWwindow* /*window*/, double xpos, double ypos)
{
    if (!g_mouseLookActive) return;

    if (g_firstMouse) {
        g_lastMouseX = xpos;
        g_lastMouseY = ypos;
        g_firstMouse = false;
        return;
    }

    float xOffset = static_cast<float>(xpos - g_lastMouseX);
    float yOffset = static_cast<float>(g_lastMouseY - ypos);
    g_lastMouseX = xpos;
    g_lastMouseY = ypos;

    // the player turns with the mouse
    g_playerYaw += xOffset * MOUSE_SENSITIVITY;
    g_pitch     += yOffset * MOUSE_SENSITIVITY;
    clampPitch();
}

// scroll to zoom
void scrollCallback(GLFWwindow* /*window*/, double /*xoffset*/, double yoffset)
{
    g_fov             -= static_cast<float>(yoffset) * 2.0f;
    g_orthoHalfHeight -= static_cast<float>(yoffset) * 0.5f;

    g_fov             = glm::clamp(g_fov, 20.0f, 90.0f);
    g_orthoHalfHeight = glm::clamp(g_orthoHalfHeight, 1.0f, 15.0f);
}

void keyCallback(GLFWwindow* /*window*/, int key, int /*scancode*/, int action, int /*mods*/)
{
    if (action != GLFW_PRESS) return;

    switch (key) {
    //req: first / third person camera switch
    case GLFW_KEY_C:
        g_thirdPerson = !g_thirdPerson;
        std::cout << (g_thirdPerson ? "Third person" : "First person") << std::endl;
        break;

    //req: switch scenes at any time
    case GLFW_KEY_TAB:
        switchScene();
        break;

    // keyboard shortcuts for the four view buttons
    case GLFW_KEY_4: setViewMode(VIEW_TOP);         break;
    case GLFW_KEY_5: setViewMode(VIEW_FRONT);       break;
    case GLFW_KEY_6: setViewMode(VIEW_SIDE);        break;
    case GLFW_KEY_7: setViewMode(VIEW_PERSPECTIVE); break;

    //req: return to normal navigation
    case GLFW_KEY_R:
        returnToNormalView();
        break;
    }
}

void setupPlayerCamera(GLFWwindow* window)
{
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetKeyCallback(window, keyCallback);

    keepPlayerInside();
}

//req: frame-rate independent keyboard movement and turning
void processInput(GLFWwindow* window, float deltaTime)
{
    // speed * deltatime keeps it the same on any computer
    float speed = MOVE_SPEED * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        speed *= SPRINT_MULTIPLIER;

    // turning with the arrow keys
    float turn = ARROW_TURN_SPEED * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT)  == GLFW_PRESS) g_playerYaw -= turn;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) g_playerYaw += turn;

    //req: up and down arrows look up and down
    if (glfwGetKey(window, GLFW_KEY_UP)   == GLFW_PRESS) g_pitch += turn;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) g_pitch -= turn;
    clampPitch();

    // walking works in every view
    glm::vec3 front = getWalkFront();
    glm::vec3 right = glm::normalize(glm::cross(front, WORLD_UP));

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) g_playerPos += front * speed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) g_playerPos -= front * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) g_playerPos += right * speed;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) g_playerPos -= right * speed;

    glm::vec3 wanted = g_playerPos;
    keepPlayerInside();

    // sound timers
    static float stepTimer = 0.0f;
    static float bumpTimer = 0.0f;
    stepTimer -= deltaTime;
    bumpTimer -= deltaTime;

    bool moving = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS
               || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;

    //req: footstep sound effect (player movement)
    if (moving && stepTimer <= 0.0f) {
        playSound(SND_STEP);
        stepTimer = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ? 0.25f : 0.5f;
    }

    //req: boundary hit sound effect (bump)
    bool hitWall = std::abs(wanted.x - g_playerPos.x) > 0.0001f || std::abs(wanted.z - g_playerPos.z) > 0.0001f;
    if (hitWall && bumpTimer <= 0.0f) {
        playSound(SND_BUMP);
        bumpTimer = 0.6f;
    }
}

// camera matrices

glm::vec3 getEyePosition()
{
    return g_playerPos + glm::vec3(0.0f, PLAYER_EYE_HEIGHT, 0.0f);
}

glm::vec3 getLookDirection()
{
    return getLookFront(g_playerYaw, g_pitch);
}

glm::mat4 getViewMatrix(bool horrorMode, float time)
{
    SceneInfo& scene  = currentScene();
    glm::vec3  center = scene.center;

    //req: top / front / side / perspective views
    if (g_viewMode == VIEW_TOP) {
        return glm::lookAt(center + glm::vec3(0.0f, FIXED_VIEW_DISTANCE, 0.0f),
                           center, glm::vec3(0.0f, 0.0f, -1.0f));
    }
    if (g_viewMode == VIEW_FRONT) {
        return glm::lookAt(center + glm::vec3(0.0f, 0.0f, FIXED_VIEW_DISTANCE),
                           center, WORLD_UP);
    }
    if (g_viewMode == VIEW_SIDE) {
        return glm::lookAt(center + glm::vec3(FIXED_VIEW_DISTANCE, 0.0f, 0.0f),
                           center, WORLD_UP);
    }

    float yaw   = g_playerYaw;
    float pitch = g_pitch;
    glm::vec3 eye;
    float roll = 0.0f;

    //req: horror camera movement (shaky, swaying camera)
    if (horrorMode) {
        // every few seconds the shaking gets much stronger
        float burst = 1.0f + 3.0f * std::pow(std::max(0.0f, std::sin(time * 0.5f)), 8.0f);

        yaw   += (1.5f * std::sin(time * 0.9f) + 0.3f * std::sin(time * 23.0f)) * burst;
        pitch += (1.0f * std::sin(time * 1.3f) + 0.3f * std::sin(time * 19.0f)) * burst;
        roll   = 4.0f * std::sin(time * 0.6f);
    }

    glm::vec3 front = getLookFront(yaw, pitch);

    if (g_viewMode == VIEW_PERSPECTIVE) {
        // fixed 3d view from a corner of the room
        eye   = center + glm::vec3(scene.roomHalfSize - 0.4f, 2.5f, scene.roomHalfSize - 0.4f);
        front = glm::normalize(center - glm::vec3(0.0f, 0.6f, 0.0f) - eye);
    }
    else {
        glm::vec3 head = g_playerPos + glm::vec3(0.0f, PLAYER_EYE_HEIGHT, 0.0f);

        //req: first person camera (eyes of the player)
        eye = head;

        //req: third person camera (behind the player)
        if (g_thirdPerson) {
            eye = head - front * THIRD_PERSON_DISTANCE + WORLD_UP * THIRD_PERSON_HEIGHT;
        }
    }

    if (horrorMode) {
        // small head bob
        eye.y += 0.04f * std::sin(time * 2.3f);
    }

    // tilt the camera sideways (roll) for the horror effect
    glm::vec3 right = glm::normalize(glm::cross(front, WORLD_UP));
    glm::vec3 up    = glm::normalize(glm::cross(right, front));
    float rollRad   = glm::radians(roll);
    up = glm::normalize(up * std::cos(rollRad) + right * std::sin(rollRad));

    return glm::lookAt(eye, eye + front, up);
}

glm::mat4 getProjectionMatrix(int width, int height)
{
    float aspect = static_cast<float>(width) / static_cast<float>(height);

    //req: top / front / side use an orthographic camera
    if (g_viewMode == VIEW_TOP || g_viewMode == VIEW_FRONT || g_viewMode == VIEW_SIDE) {
        float halfH = g_orthoHalfHeight;
        float halfW = halfH * aspect;

        // start just inside the room so the near wall doesnt block the view
        float nearCut = FIXED_VIEW_DISTANCE - currentScene().roomHalfSize + 0.15f;
        return glm::ortho(-halfW, halfW, -halfH, halfH, nearCut, FIXED_VIEW_DISTANCE * 2.0f);
    }

    //req: perspective camera
    return glm::perspective(glm::radians(g_fov), aspect, NEAR_PLANE, FAR_PLANE);
}

// player model

//req: draw the player model
void drawPlayer(const Model& player, GLint locModel)
{
    // in first person we are inside the head, so do not draw the body
    if (g_viewMode == VIEW_NORMAL && !g_thirdPerson) return;

    // put the feet on the floor
    float height = currentScene().floorY - player.getBottom() * PLAYER_SCALE;

    glm::mat4 model = glm::translate(glm::mat4(1.0f),
                                     glm::vec3(g_playerPos.x, height, g_playerPos.z));
    // face the walking direction
    model = glm::rotate(model, glm::radians(-g_playerYaw + PLAYER_MODEL_TURN), WORLD_UP);
    model = glm::scale(model, glm::vec3(PLAYER_SCALE));

    glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(model));
    player.draw();
}
