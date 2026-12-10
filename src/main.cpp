#include <glad/glad.h>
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
#include "PlayerCamera.h"
#include "Audio.h"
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

    // load opengl functions after the context exists
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialise glad\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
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

        // keep the model alive only while the context exists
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
// load the player model
std::string playerFolder =
    std::string(PROJECT_ROOT) +
    "/assets/models/lucia/";

Model player(
    playerFolder + "Lucia_gta6.obj",
    playerFolder + "Lucia-textures/textures/Torso-C.jpg"
);
// mouse, keyboard and view buttons for the player camera
setupPlayerCamera(window);
        initAudio(); // start the sound system
initViewButtons();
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

// warm light near the lamp shade
glUniform3f(
    glGetUniformLocation(program, "pointPosition"),
    -0.65f, 0.9f, -0.1f
);

glUniform3f(
    glGetUniformLocation(program, "spotPosition"),
    1.5f, 2.5f, 2.0f
);

// aim the spotlight at the model's centre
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
bool lWasPressed = false;   // l changes the lamp colour
int lampColorMode = 0;
std::string lastTitle;

// study interactions use the shared interaction system
InteractionSystem studyInteractions;

Interactable globeObject;
globeObject.name = "Globe";
globeObject.position = glm::vec3(-1.8f, 0.3f, 0.3f);
globeObject.range = 3.5f;
globeObject.maxAngle = 40.0f;
globeObject.cameraSpot = glm::vec3(-0.6f, 0.7f, 1.7f);
globeObject.reaction = Reaction::Spin;
int globeId = studyInteractions.add(globeObject);

Interactable chestObject;
chestObject.name = "Chest";
chestObject.position = glm::vec3(1.4f, -0.35f, -3.1f);
chestObject.range = 3.0f;
chestObject.maxAngle = 40.0f;
chestObject.cameraSpot = glm::vec3(1.4f, 0.45f, -1.7f);
chestObject.reaction = Reaction::Open;
int chestId = studyInteractions.add(chestObject);

Interactable clockObject;
clockObject.name = "Clock";
clockObject.position = glm::vec3(-0.3f, 0.5f, -3.5f);
clockObject.range = 3.5f;
clockObject.maxAngle = 35.0f;
clockObject.cameraSpot = glm::vec3(-0.3f, 0.7f, -1.7f);
clockObject.reaction = Reaction::Rock;
int clockId = studyInteractions.add(clockObject);

Interactable lampObject;
lampObject.name = "Lamp";
lampObject.position = glm::vec3(-0.65f, 0.2f, -0.15f);
lampObject.range = 3.0f;
lampObject.maxAngle = 40.0f;
lampObject.cameraSpot = glm::vec3(-1.2f, 0.6f, 1.0f);
lampObject.reaction = Reaction::Glow;
lampObject.glowColor = glm::vec3(1.4f, 0.75f, 0.25f);
int lampId = studyInteractions.add(lampObject);

// player position (set in playercamera.cpp)
glm::vec3 playerPosition = g_playerPos;
// camera look direction (bedroom scene, naaz)
glm::vec3 cameraFront = glm::normalize(
    glm::vec3(0.0f, 0.0f, 0.0f) - playerPosition
);
float lastFrameTime = static_cast<float>(glfwGetTime());

// scene 2 and horror objects (naaz)
// load the bedroom, keep running the study if models are missing
std::unique_ptr<BedroomScene> bedroom;
try {
    bedroom = std::make_unique<BedroomScene>();
} catch (const std::exception& error) {
    std::cerr << "Bedroom not loaded: " << error.what() << '\n';
}


// horror fade, 0 = off, 1 = on
float horrorFade = 0.0f;

// interactions always play in first person
// if the player was in third person, switch back once the interaction ends
bool returnToThirdPerson = false;
auto firstPersonWhileBusy = [&](bool busy) {
    if (busy && g_thirdPerson) {
        returnToThirdPerson = true;
        g_thirdPerson = false;
    } else if (!busy && returnToThirdPerson) {
        returnToThirdPerson = false;
        g_thirdPerson = true;
    }
};

GLint glowLocation = glGetUniformLocation(program, "glowColor");
GLint pointPositionLocation = glGetUniformLocation(program, "pointPosition");
glUniform3f(glowLocation, 0.0f, 0.0f, 0.0f);

        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
bool hPressed = glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;

// toggle once per press
if (hPressed && !hWasPressed) {
    horrorMode = !horrorMode;
    // horror sound loop while horror mode is on
    if (horrorMode) loopSound(SND_HORROR); else stopSound(SND_HORROR);
}

hWasPressed = hPressed;

// window title shows the current scene and horror state
std::string title = std::string("Haunted House - ")
                  + (g_currentScene == 1 ? "Study" : "Bedroom")
                  + (horrorMode ? " - Horror ON" : "");
if (title != lastTitle) {
    glfwSetWindowTitle(window, title.c_str());
    lastTitle = title;
}

// l changes the lamp light colour
bool lPressed = glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS;
if (lPressed && !lWasPressed) {
    lampColorMode = (lampColorMode + 1) % 3;
}
lWasPressed = lPressed;
// frame time
float currentTime = static_cast<float>(glfwGetTime());
float deltaTime = currentTime - lastFrameTime;
lastFrameTime = currentTime;
// move and turn the player (frame-rate independent)
processInput(window, deltaTime);
playerPosition = g_playerPos;
            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }

            int width, height;
            glfwGetFramebufferSize(window, &width, &height);

            if (width == 0 || height == 0) {
                continue;
            }
// camera view for the current mode
view = getViewMatrix(horrorMode, currentTime);
glUniformMatrix4fv(
    viewLocation,
    1,
    GL_FALSE,
    glm::value_ptr(view)
);
            glViewport(0, 0, width, height);
            glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            // perspective or orthographic projection
            glm::mat4 projection = getProjectionMatrix(width, height);

            glUniformMatrix4fv(
                projectionLocation, 1, GL_FALSE,
                glm::value_ptr(projection)
            );
            // hold 1, 2 or 3 to isolate a light
bool moonOnly = glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS;
bool pointOnly = glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS;
bool spotOnly = glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS;

bool inspecting = moonOnly || pointOnly || spotOnly;

float moonStrength = (!inspecting || moonOnly) ? 1.0f : 0.0f;
float pointStrength = (!inspecting || pointOnly) ? 1.0f : 0.0f;
float spotStrength = (!inspecting || spotOnly) ? 1.0f : 0.0f;

float time = static_cast<float>(glfwGetTime());

glm::vec3 moonColor(0.25f, 0.32f, 0.50f);
// lamp colour presets: warm, cool, green
const glm::vec3 lampColors[3] = {
    glm::vec3(1.20f, 0.65f, 0.25f),
    glm::vec3(0.35f, 0.60f, 1.20f),
    glm::vec3(0.40f, 1.10f, 0.50f)
};
glm::vec3 pointColor = lampColors[lampColorMode];

// lamp brightness pulses slowly without any key
pointColor *= 0.9f + 0.1f * std::sin(time * 1.5f);
glm::vec3 spotColor(0.90f, 0.95f, 1.10f);

glm::vec3 spotPosition(1.5f, 2.5f, 2.0f);
glm::vec3 spotTarget(0.0f);

// bedroom spotlight shines on the bed
if (g_currentScene == 2) {
    spotPosition = glm::vec3(0.0f, 2.6f, 0.5f);
    spotTarget = glm::vec3(0.0f, -0.4f, -2.8f);
}

if (horrorMode) {
    moonColor *= 0.25f;

    // uneven flicker
    float flicker =
        0.55f +
        0.25f * std::sin(time * 7.0f) +
        0.15f * std::sin(time * 13.0f);

    pointColor = glm::vec3(1.0f, 0.20f, 0.08f) * flicker;
    spotColor *= 0.45f;

    spotPosition.x += 0.5f * std::sin(time * 0.7f);
    spotTarget.x += 0.7f * std::sin(time * 0.9f);
    spotTarget.z += 0.4f * std::cos(time * 0.6f);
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

// scene 2 and horror objects (naaz)
horrorFade = fadeHorror(horrorFade, horrorMode, deltaTime);

// scene 2 uses the same player, boundaries and cameras as scene 1
// lamp light follows the scene
if (g_currentScene == 2 && bedroom) {
    glUniform3fv(pointPositionLocation, 1,
                 glm::value_ptr(bedroom->lampPosition()));

    // interactions (e), camera glides to the object and back
    // e does nothing in the top, front and side views
    if (g_viewMode == VIEW_NORMAL || bedroom->isBusy()) {
        bedroom->update(window, deltaTime, playerPosition, getLookDirection());
    }
    firstPersonWhileBusy(bedroom->isBusy());
    g_playerPos = playerPosition;

    if (bedroom->isBusy() && g_viewMode == VIEW_NORMAL) {
        glm::vec3 eye = getEyePosition();
        view = bedroom->view(eye, eye + getLookDirection());
        glUniformMatrix4fv(viewLocation, 1, GL_FALSE, glm::value_ptr(view));
    }
} else {
    glUniform3f(pointPositionLocation, -0.65f, 0.9f, -0.1f);

    // study interactions (e or o), camera glides to the object and back
    // e does nothing in the top, front and side views
    if (g_viewMode == VIEW_NORMAL || studyInteractions.isBusy()) {
        studyInteractions.update(window, deltaTime, playerPosition, getLookDirection());
    }
    firstPersonWhileBusy(studyInteractions.isBusy());
    g_playerPos = playerPosition;

    if (studyInteractions.isBusy() && g_viewMode == VIEW_NORMAL) {
        glm::vec3 eye = getEyePosition();
        view = studyInteractions.view(eye, eye + getLookDirection());
        glUniformMatrix4fv(viewLocation, 1, GL_FALSE, glm::value_ptr(view));
    }
}

// switch scenes (scene 1 only drawn when active)
if (g_currentScene == 1) {
// floor below the furniture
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

// match walls to the floor edges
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
// shelf near the back wall
glm::mat4 shelfModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(-1.8f, 0.35f, -3.5f)
);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(shelfModel)
);
shelf.draw();
// clock beside the bookshelf
glm::mat4 clockModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(-0.3f, 0.35f, -3.5f)
);

// horror: clock rocks on its base (naaz)
clockModel = rotateAround(
    clockModel, glm::vec3(0.0f, clock.getBottom(), 0.0f),
    horrorFade * 3.0f * std::sin(time * 1.7f), glm::vec3(0, 0, 1)
);

// clock rocks on interaction
clockModel = studyInteractions.animate(clockId, clockModel, glm::vec3(0.0f, clock.getBottom(), 0.0f));

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(clockModel)
);
clock.draw();
// globe beside the desk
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

// globe stand
glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(globeModel)
);
globe.drawMesh(0);

// centre of the globe sphere
glm::vec3 sphereCenter(-0.0639353f, 0.346364f, 0.081445f);

// globe sphere spins on interaction
glm::mat4 sphereModel = studyInteractions.animate(globeId, globeModel, sphereCenter);

// rotating sphere
glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(sphereModel)
);
globe.drawMesh(1);
// painting beside the clock
glm::mat4 paintingModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(1.4f, 1.1f, -3.85f)
);

paintingModel = glm::scale(
    paintingModel,
    glm::vec3(0.6f)
);

// horror: painting swings on its nail (naaz)
// models are centred so the top is at -getbottom()
paintingModel = rotateAround(
    paintingModel, glm::vec3(0.0f, -painting.getBottom(), 0.0f),
    horrorFade * 12.0f * std::sin(time * 1.1f), glm::vec3(0, 0, 1)
);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(paintingModel)
);
painting.draw();
// chest on the floor under the painting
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
// chest is drawn later so the lid can move
// table on the floor
float tableFloorHeight = -0.65f;

glm::mat4 tableModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(0.0f, tableFloorHeight - table.getBottom(), 0.0f)
);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(tableModel)
);
table.draw();
float lampScale = 0.25f;

// table position after lowering it
float tableY = tableFloorHeight - table.getBottom();

// tabletop height
float tableTop = tableY + 0.40f;
// lamp base on the tabletop
float lampHeight = tableTop - lamp.getBottom() * lampScale;
glm::mat4 lampModel = glm::translate(
    glm::mat4(1.0f),
    glm::vec3(-0.65f, lampHeight, -0.15f)
);
// face the lamp toward the chair
lampModel = glm::rotate(
    lampModel,
    glm::radians(180.0f),
    glm::vec3(0.0f, 1.0f, 0.0f)
);
lampModel = glm::scale(
    lampModel,
    glm::vec3(lampScale)
);

// lamp glows on interaction
glUniform3fv(glowLocation, 1, glm::value_ptr(studyInteractions.glow(lampId)));
glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(lampModel)
);
lamp.draw();
glUniform3f(glowLocation, 0.0f, 0.0f, 0.0f);
// chair beside the table, facing the desk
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

// horror: chair drags away from the desk (naaz)
chairModel = slide(
    chairModel,
    glm::vec3(0.0f, 0.0f, horrorFade * 0.5f * (0.5f + 0.5f * std::sin(time * 0.6f)))
);

// chest base
glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(chestModel)
);

chest.drawMesh(0);
chest.drawMesh(2);
chest.drawMesh(3);
chest.drawMesh(4);

// back edge of the lid after scaling
glm::vec3 lidHinge(0.0f, 0.2350f, -0.5452f);
// chest lid opens on interaction, then closes by itself
glm::mat4 lidModel = studyInteractions.animate(chestId, chestModel, lidHinge);

glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(lidModel)
);

chest.drawMesh(1);

// chair in its original position
glUniformMatrix4fv(
    modelLocation, 1, GL_FALSE, glm::value_ptr(chairModel)
);

chair.draw();
} else if (bedroom) {
    // draw scene 2 (bedroom)
    bedroom->draw(modelLocation, glowLocation, time, horrorFade);
}
// draw the player in both scenes
drawPlayer(player, modelLocation);
// draw the four view buttons on top
drawViewButtons();
            glfwSwapBuffers(window);
        }
        destroyViewButtons();
        destroyAudio();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        result = 1;
    }

    glDeleteProgram(program);
    glfwDestroyWindow(window);
    glfwTerminate();

    return result;
}