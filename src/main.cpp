// macOS provides the OpenGL 3.3+ functions directly.
// Windows and Linux need GLEW to load them at runtime.
#ifdef __APPLE__
#define GLFW_INCLUDE_GLCOREARB
#else
#include <GL/glew.h>
#endif
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include "Model.h"
#include "BedroomScene.h"
#include "Animation.h"
#include <cmath>
#include <memory>
#include <algorithm>

void resizeWindow(GLFWwindow*, int width, int height)
{
    glViewport(0, 0, width, height);
}

void reportError(int code, const char* message)
{
    std::cerr << "GLFW error " << code << ": " << message << '\n';
}

std::string readFile(const std::string& path)
{
    std::ifstream file(path);

    if (!file) {
        throw std::runtime_error("Cannot open: " + path);
    }

    std::stringstream contents;
    contents << file.rdbuf();
    return contents.str();
}

GLuint compileShader(GLenum type, const std::string& path)
{
    std::string source = readFile(path);
    const char* sourcePointer = source.c_str();

    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &sourcePointer, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success) {
        char message[2048];
        glGetShaderInfoLog(shader, sizeof(message), nullptr, message);
        glDeleteShader(shader);
        throw std::runtime_error(path + "\n" + message);
    }

    return shader;
}

GLuint createShaderProgram()
{
    std::string root = PROJECT_ROOT;

    GLuint vertex = compileShader(
        GL_VERTEX_SHADER, root + "/shaders/scene.vert"
    );

    GLuint fragment;
    try {
        fragment = compileShader(
            GL_FRAGMENT_SHADER, root + "/shaders/scene.frag"
        );
    } catch (...) {
        glDeleteShader(vertex);
        throw;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success) {
        char message[2048];
        glGetProgramInfoLog(program, sizeof(message), nullptr, message);
        glDeleteProgram(program);
        throw std::runtime_error(std::string("Shader link failed: ") + message);
    }

    return program;
}

int main()
{
    glfwSetErrorCallback(reportError);

    if (!glfwInit()) {
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(
        1200, 800, "Haunted House - Study", nullptr, nullptr
    );

    if (!window) {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);

#ifndef __APPLE__
    // Load the OpenGL functions (must happen after the context exists).
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialise GLEW\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
#endif
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, resizeWindow);
    glEnable(GL_DEPTH_TEST);

    GLuint program = 0;
    int result = 0;

    try {
        program = createShaderProgram();
        glUseProgram(program);

        std::string folder =
            std::string(PROJECT_ROOT) +
            "/assets/models/painted_wooden_table_1k/";

        // Keep the model alive only while the OpenGL context exists.
        Model table(
            folder + "painted_wooden_table_1k.fbx",
            folder + "textures/painted_wooden_table_diff_1k.jpg"
        );
std::string chairFolder =
    std::string(PROJECT_ROOT) +
    "/assets/models/painted_wooden_chair_02_1k/";

Model chair(
    chairFolder + "painted_wooden_chair_02_1k.fbx",
    chairFolder + "textures/painted_wooden_chair_02_diff_1k.jpg"
);
Model floor(
    std::string(PROJECT_ROOT) + "/assets/models/study_floor/floor.obj",
    std::string(PROJECT_ROOT) + "/assets/textures/study_floor.jpg"
);Model walls(
    std::string(PROJECT_ROOT) + "/assets/models/study_room/walls.obj",
    std::string(PROJECT_ROOT) + "/assets/textures/study_wall.jpg"
);
std::string shelfFolder =
    std::string(PROJECT_ROOT) +
    "/assets/models/Shelf_01_1k/";

Model shelf(
    shelfFolder + "Shelf_01_1k.fbx",
    shelfFolder + "textures/Shelf_01_diff_1k.jpg"
);std::string lampFolder =
    std::string(PROJECT_ROOT) +
    "/assets/models/bankers_lamp/";

Model lamp(
    lampFolder + "obj/SM_DeskLamp_Antique_01.obj",
    lampFolder + "_Textures/T_DeskLamp_Antique_01_Albedo.png"
);
std::string clockFolder =
    std::string(PROJECT_ROOT) +
    "/assets/models/vintage_grandfather_clock_01_1k/";

Model clock(
    clockFolder + "vintage_grandfather_clock_01_1k.gltf",
    clockFolder + "textures/vintage_grandfather_clock_01_diff_1k.jpg"
);
std::string globeFolder =
    std::string(PROJECT_ROOT) +
    "/assets/models/antique_globe/";

Model globe(
    globeFolder + "globe_separated.glb",
    globeFolder + "Textures/Diffuse.png"
);
 std::string paintingFolder =
    std::string(PROJECT_ROOT) +
    "/assets/models/fancy_picture_frame_01_1k/";

Model painting(
    paintingFolder + "fancy_picture_frame_01_1k.gltf",
    paintingFolder + "textures/fancy_picture_frame_01_diff_1k.jpg"
);
std::string chestFolder =
    std::string(PROJECT_ROOT) +
    "/assets/models/treasure_chest_1k/";

Model chest(
    chestFolder + "treasure_chest_1k.gltf",
    chestFolder + "textures/treasure_chest_diff_1k.jpg"
);
        GLint modelLocation = glGetUniformLocation(program, "model");
        GLint viewLocation = glGetUniformLocation(program, "view");
        GLint projectionLocation =
            glGetUniformLocation(program, "projection");

        glUniform1i(
            glGetUniformLocation(program, "diffuseTexture"), 0
        );
        GLint directionalColorLocation =
    glGetUniformLocation(program, "directionalColor");
GLint pointColorLocation =
    glGetUniformLocation(program, "pointColor");
GLint spotColorLocation =
    glGetUniformLocation(program, "spotColor");

glUniform3f(
    glGetUniformLocation(program, "directionalDirection"),
    -0.5f, -1.0f, -0.3f
);

// Place the warm light near the lamp shade
glUniform3f(
    glGetUniformLocation(program, "pointPosition"),
    -0.65f, 0.9f, -0.1f
);

glUniform3f(
    glGetUniformLocation(program, "spotPosition"),
    1.5f, 2.5f, 2.0f
);

// Aim the spotlight from its position toward the model's centre.
glUniform3f(
    glGetUniformLocation(program, "spotDirection"),
    -1.5f, -2.5f, -2.0f
);

glm::vec3 cameraTarget(0.0f, 0.0f, 0.0f);

glm::mat4 view = glm::lookAt(
    glm::vec3(3.0f, 1.8f, 3.5f),
    cameraTarget,
    glm::vec3(0.0f, 1.0f, 0.0f)
);

        glUniformMatrix4fv(
            viewLocation, 1, GL_FALSE, glm::value_ptr(view)
        );

        glm::mat4 model(1.0f);

        glUniformMatrix4fv(
            modelLocation, 1, GL_FALSE, glm::value_ptr(model)
        );
        bool horrorMode = false;
bool hWasPressed = false;

// Chest opening animation
bool chestOpen = false;
bool oWasPressed = false;

float lidAngle = 0.0f;
// Globe interaction
bool globeSpinning = false;
bool eWasPressed = false;
float globeAngle = 0.0f;
// Player's starting position
glm::vec3 playerPosition(3.0f, 1.8f, 3.5f);
// Camera viewing direction
glm::vec3 cameraFront = glm::normalize(
    glm::vec3(0.0f, 0.0f, 0.0f) - playerPosition
);
float lastFrameTime = static_cast<float>(glfwGetTime());

// ---- Scene 2 and horror objects (Naaz) ----
// Load the bedroom. If its models haven't been downloaded yet we
// just keep the study running instead of closing the program.
std::unique_ptr<BedroomScene> bedroom;
try {
    bedroom = std::make_unique<BedroomScene>();
} catch (const std::exception& error) {
    std::cerr << "Bedroom not loaded: " << error.what() << '\n';
}

int currentScene = 1;
bool tabWasPressed = false;

// 0 = horror off, 1 = fully on. Fades so objects don't jump.
float horrorFade = 0.0f;

GLint glowLocation = glGetUniformLocation(program, "glowColor");
GLint pointPositionLocation = glGetUniformLocation(program, "pointPosition");
glUniform3f(glowLocation, 0.0f, 0.0f, 0.0f);

        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            // Temporary test for arrow keys
if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
    std::cout << "LEFT arrow detected!" << std::endl;
}

if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
    std::cout << "RIGHT arrow detected!" << std::endl;
}
bool hPressed = glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;

// Toggle once per press, rather than once per frame.
if (hPressed && !hWasPressed) {
    horrorMode = !horrorMode;

    glfwSetWindowTitle(
        window,
        horrorMode
            ? "Haunted House - Horror ON"
            : "Haunted House - Study"
    );
}

hWasPressed = hPressed;
// Press O to open or close the chest when nearby
bool oPressed = glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS;

// Chest position in the room
glm::vec3 chestPosition(1.4f, 0.0f, -3.1f);

// Maximum interaction distance
float chestInteractionRange = 4.0f;

// Calculate horizontal distance from player to chest
float distanceToChest = glm::length(
    glm::vec2(
        playerPosition.x - chestPosition.x,
        playerPosition.z - chestPosition.z
    )
);
// Debug: show distance when O is pressed
if (oPressed && !oWasPressed) {
    std::cout << "Distance to chest: "
              << distanceToChest << std::endl;
}
// Debug chest interaction
if (oPressed && !oWasPressed) {
    std::cout << "Player X: " << playerPosition.x
              << " Z: " << playerPosition.z
              << " | Chest X: " << chestPosition.x
              << " Z: " << chestPosition.z
              << " | Distance: " << distanceToChest
              << " | Range: " << chestInteractionRange
              << std::endl;
}
// Open or close only when close enough
if (oPressed && !oWasPressed) {

    std::cout << "Distance to chest: "
              << distanceToChest << std::endl;

    if (distanceToChest <= chestInteractionRange) {
        chestOpen = !chestOpen;
        std::cout << "Chest toggled!" << std::endl;
    } else {
        std::cout << "Too far from chest!" << std::endl;
    }
}
oWasPressed = oPressed;
// Detect a single press of E
bool ePressed = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;

// Globe interaction position and range
glm::vec3 globePosition(-1.8f, -0.05f, 0.3f);
float globeInteractionRange = 3.5f;

// Use the player's actual position
glm::vec3 cameraPosition = playerPosition;

// Calculate horizontal distance to the globe
float distanceToGlobe = glm::length(
    glm::vec2(
        cameraPosition.x - globePosition.x,
        cameraPosition.z - globePosition.z
    )
);

// Rotate globe only when the player is nearby
if (ePressed && !eWasPressed && !globeSpinning) {

    std::cout << "Distance to globe: "
              << distanceToGlobe << std::endl;

    if (distanceToGlobe <= globeInteractionRange) {
        globeSpinning = true;
        globeAngle = 0.0f;

        std::cout << "Globe rotating!" << std::endl;
    } else {
        std::cout << "Too far from globe!" << std::endl;
    }
}
eWasPressed = ePressed;
// Move the lid gradually toward its target angle
float currentTime = static_cast<float>(glfwGetTime());
float deltaTime = currentTime - lastFrameTime;
lastFrameTime = currentTime;
// Camera rotation speed
float rotationSpeed = 90.0f * deltaTime;

// Turn camera left
if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
    cameraFront = glm::vec3(
        glm::rotate(
            glm::mat4(1.0f),
            glm::radians(rotationSpeed),
            glm::vec3(0.0f, 1.0f, 0.0f)
        ) * glm::vec4(cameraFront, 0.0f)
    );
}

// Turn camera right
if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
    cameraFront = glm::vec3(
        glm::rotate(
            glm::mat4(1.0f),
            glm::radians(-rotationSpeed),
            glm::vec3(0.0f, 1.0f, 0.0f)
        ) * glm::vec4(cameraFront, 0.0f)
    );
}

cameraFront = glm::normalize(cameraFront);
// Player movement using WASD
float moveSpeed = 2.0f * deltaTime;
// Move in the direction the camera is facing
glm::vec3 forward = cameraFront;
forward.y = 0.0f;
forward = glm::normalize(forward);

// Direction to the player's right
glm::vec3 right = glm::normalize(
    glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f))
);

if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
    playerPosition += forward * moveSpeed;
}

if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
    playerPosition -= forward * moveSpeed;
}

if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
    playerPosition -= right * moveSpeed;
}

if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
    playerPosition += right * moveSpeed;
}
// Animate the globe after interaction
if (globeSpinning) {
    globeAngle += 120.0f * deltaTime;

    // Complete one full rotation, then reset
    if (globeAngle >= 360.0f) {
        globeAngle = 0.0f;
        globeSpinning = false;
    }
}
float targetAngle = chestOpen ? -75.0f : 0.0f;
float animationSpeed = 60.0f;

if (lidAngle < targetAngle) {
    lidAngle = std::min(lidAngle + animationSpeed * deltaTime, targetAngle);
} else if (lidAngle > targetAngle) {
    lidAngle = std::max(lidAngle - animationSpeed * deltaTime, targetAngle);
}
            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }

            int width, height;
            glfwGetFramebufferSize(window, &width, &height);

            if (width == 0 || height == 0) {
                continue;
            }
// Update the camera every frame
view = glm::lookAt(
    playerPosition,
    playerPosition + cameraFront,
    glm::vec3(0.0f, 1.0f, 0.0f)
);
glUniformMatrix4fv(
    viewLocation,
    1,
    GL_FALSE,
    glm::value_ptr(view)
);
            glViewport(0, 0, width, height);
            glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            glm::mat4 projection = glm::perspective(
                glm::radians(45.0f),
                static_cast<float>(width) /
                    static_cast<float>(height),
                0.1f,
                100.0f
            );

            glUniformMatrix4fv(
                projectionLocation, 1, GL_FALSE,
                glm::value_ptr(projection)
            );
            // Hold 1, 2, or 3 to isolate a light and inspect its effect
bool moonOnly = glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS;
bool pointOnly = glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS;
bool spotOnly = glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS;

bool inspecting = moonOnly || pointOnly || spotOnly;

float moonStrength = (!inspecting || moonOnly) ? 1.0f : 0.0f;
float pointStrength = (!inspecting || pointOnly) ? 1.0f : 0.0f;
float spotStrength = (!inspecting || spotOnly) ? 1.0f : 0.0f;

float time = static_cast<float>(glfwGetTime());

glm::vec3 moonColor(0.25f, 0.32f, 0.50f);
glm::vec3 pointColor(1.20f, 0.65f, 0.25f);
glm::vec3 spotColor(0.90f, 0.95f, 1.10f);

glm::vec3 spotPosition(1.5f, 2.5f, 2.0f);
glm::vec3 spotTarget(0.0f);

if (horrorMode) {
    moonColor *= 0.25f;

    // Uneven, time-based flickering.
    float flicker =
        0.55f +
        0.25f * std::sin(time * 7.0f) +
        0.15f * std::sin(time * 13.0f);

    pointColor = glm::vec3(1.0f, 0.20f, 0.08f) * flicker;
    spotColor *= 0.45f;

    spotPosition.x += 0.5f * std::sin(time * 0.7f);
    spotTarget.x = 0.7f * std::sin(time * 0.9f);
    spotTarget.z = 0.4f * std::cos(time * 0.6f);
}

moonColor *= moonStrength;
pointColor *= pointStrength;
spotColor *= spotStrength;

glm::vec3 spotDirection = spotTarget - spotPosition;

glUniform3fv(
    directionalColorLocation, 1, glm::value_ptr(moonColor)
);

glUniform3fv(
    pointColorLocation, 1, glm::value_ptr(pointColor)
);

glUniform3fv(
    spotColorLocation, 1, glm::value_ptr(spotColor)
);

glUniform3fv(
    glGetUniformLocation(program, "spotPosition"),
    1, glm::value_ptr(spotPosition)
);

glUniform3fv(
    glGetUniformLocation(program, "spotDirection"),
    1, glm::value_ptr(spotDirection)
);

// ---- Scene 2 and horror objects (Naaz) ----
horrorFade = fadeHorror(horrorFade, horrorMode, deltaTime);

// TEMPORARY: Tab swaps between the study and the bedroom so the
// bedroom can be tested. Jana's scene switching will replace this.
bool tabPressed = glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS;

if (tabPressed && !tabWasPressed && bedroom) {
    currentScene = (currentScene == 1) ? 2 : 1;

    if (currentScene == 2) {
        playerPosition = bedroom->startPosition();
        glUniform3fv(pointPositionLocation, 1,
                     glm::value_ptr(bedroom->lampPosition()));
    } else {
        // Back to the study's starting spot and its lamp.
        playerPosition = glm::vec3(3.0f, 1.8f, 3.5f);
        glUniform3f(pointPositionLocation, -0.65f, 0.9f, -0.1f);
    }

    if (currentScene == 2) {
        cameraFront = bedroom->startDirection();
    } else {
        // The study's original view: looking at the middle of the room.
        cameraFront = glm::normalize(glm::vec3(0.0f) - playerPosition);
    }
}
tabWasPressed = tabPressed;

if (currentScene == 2) {
    bedroom->update(window, deltaTime, playerPosition, cameraFront);
    bedroom->keepInside(playerPosition);

    view = bedroom->view(playerPosition, playerPosition + cameraFront);
    glUniformMatrix4fv(viewLocation, 1, GL_FALSE, glm::value_ptr(view));

    bedroom->draw(modelLocation, glowLocation, time, horrorFade);

    glfwSwapBuffers(window);
    continue;  // the study below is not drawn
}

// Place the floor below the furniture
glm::mat4 floorModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(0.0f, -0.65f, 0.0f)
);

floorModel = glm::scale(
    floorModel,
    glm::vec3(4.0f, 1.0f, 4.0f)
);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(floorModel)
);
floor.draw();

// Match the walls to the floor edges
glm::mat4 wallModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(0.0f, 0.85f, 0.0f)
);

wallModel = glm::scale(
    wallModel,
    glm::vec3(4.0f)
);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(wallModel)
);

walls.draw();
// Keep the shelf near the back wall
glm::mat4 shelfModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(-1.8f, 0.35f, -3.5f)
);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(shelfModel)
);
shelf.draw();
// Place the clock beside the bookshelf
glm::mat4 clockModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(-0.3f, 0.35f, -3.5f)
);

// Horror: the clock rocks on its base as if about to topple (Naaz)
clockModel = rotateAround(
    clockModel, glm::vec3(0.0f, clock.getBottom(), 0.0f),
    horrorFade * 3.0f * std::sin(time * 1.7f), glm::vec3(0, 0, 1)
);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(clockModel)
);
clock.draw();
// Place the globe beside the desk
glm::mat4 globeModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(-1.8f, -0.05f, 0.3f)
);

globeModel = glm::scale(
    globeModel,
    glm::vec3(0.6f)
);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(globeModel)
);

// Temporarily display mesh 1 only
// Draw the stationary globe stand
glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(globeModel)
);
globe.drawMesh(0);

// Center of the globe sphere
glm::vec3 sphereCenter(-0.0639353f, 0.346364f, 0.081445f);

// Rotate the sphere around its own center
glm::mat4 sphereModel = glm::translate(globeModel, sphereCenter);

sphereModel = glm::rotate(
    sphereModel,
    glm::radians(globeAngle),
    glm::vec3(0.0f, 1.0f, 0.0f)
);
sphereModel = glm::translate(sphereModel, -sphereCenter);

// Draw only the rotating sphere
glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(sphereModel)
);
globe.drawMesh(1);
// Hang the painting beside the clock
glm::mat4 paintingModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(1.4f, 1.1f, -3.85f)
);

paintingModel = glm::scale(
    paintingModel,
    glm::vec3(0.6f)
);

// Horror: the painting swings on its nail (Naaz)
// Models are centred, so the top edge is at -getBottom().
paintingModel = rotateAround(
    paintingModel, glm::vec3(0.0f, -painting.getBottom(), 0.0f),
    horrorFade * 12.0f * std::sin(time * 1.1f), glm::vec3(0, 0, 1)
);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(paintingModel)
);
painting.draw();
// Rest the chest on the floor beneath the painting
float floorHeight = -0.65f;
float chestScale = 0.65f;
float chestHeight = floorHeight - chest.getBottom() * chestScale;

glm::mat4 chestModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(1.4f, chestHeight, -3.1f)
);

chestModel = glm::scale(
    chestModel,
    glm::vec3(chestScale)
);
// The chest is drawn later so its lid can move separately.
// Position the table so its lowest point touches the floor
float tableFloorHeight = -0.65f;

glm::mat4 tableModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(0.0f, tableFloorHeight - table.getBottom(), 0.0f)
);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(tableModel)
);
table.draw();
// Start near the left edge of the table
// Rest the lamp base on the tabletop
float lampScale = 0.25f;

// Table's new position after lowering it to the floor
float tableY = tableFloorHeight - table.getBottom();

// Calculate the tabletop height using the table's upper bound
float tableTop = tableY + 0.40f;
// Place the lamp base directly on the tabletop
float lampHeight = tableTop - lamp.getBottom() * lampScale;
glm::mat4 lampModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(-0.65f, lampHeight, -0.15f)
);
// Face the lamp toward the chair
lampModel = glm::rotate(
    lampModel,
    glm::radians(180.0f),
    glm::vec3(0.0f, 1.0f, 0.0f)
);
lampModel = glm::scale(
    lampModel,
    glm::vec3(lampScale)
);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(lampModel)
);
lamp.draw();
// Our loader gives every model a longest side of two units
// Scale the chair down and place it beside the table
// Face the chair toward the desk and keep its feet on the floor
float chairScale = 0.65f;
float chairHeight = -0.65f - chair.getBottom() * chairScale;

glm::mat4 chairModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(0.3f, chairHeight, 1.0f)
);

chairModel = glm::rotate(
    chairModel,
    glm::radians(180.0f),
    glm::vec3(0.0f, 1.0f, 0.0f)
);

chairModel = glm::scale(
    chairModel,
    glm::vec3(chairScale)
);

// Horror: the chair slowly drags itself away from the desk (Naaz)
chairModel = slide(
    chairModel,
    glm::vec3(0.0f, 0.0f, horrorFade * 0.5f * (0.5f + 0.5f * std::sin(time * 0.6f)))
);

// Draw the chest without moving its base
glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(chestModel)
);

chest.drawMesh(0);
chest.drawMesh(2);
chest.drawMesh(3);
chest.drawMesh(4);

// Back edge of the lid, after model scaling
glm::vec3 lidHinge(0.0f, 0.2350f, -0.5452f);
glm::mat4 lidModel = glm::translate(
    chestModel,
    lidHinge
);

lidModel = glm::rotate(
    lidModel,
    glm::radians(lidAngle),
    glm::vec3(1.0f, 0.0f, 0.0f)
);

lidModel = glm::translate(
    lidModel,
    -lidHinge
);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(lidModel)
);

chest.drawMesh(1);

// Draw the chair in its original position
glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(chairModel)
);

chair.draw();
            glfwSwapBuffers(window);
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        result = 1;
    }

    glDeleteProgram(program);
    glfwDestroyWindow(window);
    glfwTerminate();

    return result;
}