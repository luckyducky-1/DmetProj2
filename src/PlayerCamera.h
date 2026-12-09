#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>

#include "Model.h"

// the camera views we can switch between
enum ViewMode {
    VIEW_NORMAL,       // normal navigation (first or third person)
    VIEW_TOP,
    VIEW_FRONT,
    VIEW_SIDE,
    VIEW_PERSPECTIVE
};

extern glm::vec3 g_playerPos;     // player feet position
extern float     g_playerYaw;     // where the player faces (degrees)
extern int       g_currentScene;  // 1 or 2
extern bool      g_thirdPerson;   // false = first person, true = third person
extern ViewMode  g_viewMode;

// player + camera (PlayerCamera.cpp)
void      setupPlayerCamera(GLFWwindow* window);
void      processInput(GLFWwindow* window, float deltaTime);
// where the player looks from and in which direction (used for object interactions)
glm::vec3 getEyePosition();
glm::vec3 getLookDirection();

glm::mat4 getViewMatrix(bool horrorMode, float time);
glm::mat4 getProjectionMatrix(int width, int height);
void      drawPlayer(const Model& player, GLint locModel);
void      setViewMode(ViewMode mode);

// view buttons (ViewButtons.cpp)
void initViewButtons();
void drawViewButtons();
bool clickViewButton(double mouseX, double mouseY);
void destroyViewButtons();
