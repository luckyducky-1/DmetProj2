#include "Interaction.h"
#include "Animation.h"


#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace {
    // timing interactions
    const float moveInTime = 1.0f;   // camera glides to the object
    const float showTime = 3.0f;     // object reacts while we watch
    const float moveOutTime = 1.0f;  // camera glides back, object settles

    const float totalTime = moveInTime + showTime + moveOutTime;

    const glm::vec3 up(0.0f, 1.0f, 0.0f);
}

int InteractionSystem::add(const Interactable& object)
{
    objects.push_back(object);
    return static_cast<int>(objects.size()) - 1;
}

void InteractionSystem::update(
    GLFWwindow* window,
    float deltaTime,
    glm::vec3& playerPosition,
    const glm::vec3& lookDirection
)
{
    // react to the moment e goes down
    bool keyDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS
                || glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS;
    bool justPressed = keyDown && !keyWasDown;
    keyWasDown = keyDown;

    if (isBusy()) {
        // keep player still while obect reacts
        playerPosition = standingSpot;
        timer += deltaTime;

        // object has finished reacting, camera returns to normal
        if (timer >= totalTime) {
            active = -1;
            timer = 0.0f;
        }
        return;
    }

    if (!justPressed) {
        return;
    }

    // do nothing if the player is not looking at any object
    int target = findTarget(playerPosition, lookDirection);

    if (target >= 0) {
        active = target;
        timer = 0.0f;
        standingSpot = playerPosition;
    }
}

bool InteractionSystem::isBusy() const
{
    return active >= 0;
}

int InteractionSystem::findTarget(
    const glm::vec3& playerPosition,
    const glm::vec3& lookDirection
) const
{
    //looking a little up or down doesnt stop the player from interacting.
    glm::vec3 facing(lookDirection.x, 0.0f, lookDirection.z);

    if (glm::length(facing) < 0.001f) {
        return -1;
    }
    facing = glm::normalize(facing);

    int best = -1;
    float bestDistance = 0.0f;

    for (int i = 0; i < static_cast<int>(objects.size()); ++i) {
        const Interactable& object = objects[i];

        glm::vec3 toObject = object.position - playerPosition;
        toObject.y = 0.0f;

        float distance = glm::length(toObject);

        if (distance > object.range) {
            continue;  // too far away
        }

        // standing on top is not looking at the object
        if (distance > 0.001f) {
            float cosine = glm::dot(facing, toObject / distance);
            cosine = glm::clamp(cosine, -1.0f, 1.0f);
            float angle = glm::degrees(std::acos(cosine));

            if (angle > object.maxAngle) {
                continue;  // not looking at it
            }
        }

        // nearer object wins
        if (best < 0 || distance < bestDistance) {
            best = i;
            bestDistance = distance;
        }
    }

    return best;
}

float InteractionSystem::cameraBlend() const
{
    if (!isBusy()) {
        return 0.0f;
    }

    float goingIn = glm::smoothstep(0.0f, moveInTime, timer);
    float comingBack = glm::smoothstep(totalTime - moveOutTime, totalTime, timer);

    return goingIn * (1.0f - comingBack);
}

float InteractionSystem::strength(int id) const
{
    if (id != active) {
        return 0.0f;
    }

    // object reacts during the show and settles as the camera returns
    float start = glm::smoothstep(moveInTime * 0.8f, moveInTime + 0.5f, timer);
    float finish = glm::smoothstep(totalTime - moveOutTime, totalTime, timer);

    return start * (1.0f - finish);
}

glm::mat4 InteractionSystem::view(
    const glm::vec3& eye,
    const glm::vec3& target
) const
{
    float blend = cameraBlend();

    if (blend <= 0.0f) {
        return glm::lookAt(eye, target, up);
    }

    const Interactable& object = objects[active];

    glm::vec3 blendedEye = glm::mix(eye, object.cameraSpot, blend);
    glm::vec3 blendedTarget = glm::mix(target, object.position, blend);

    return glm::lookAt(blendedEye, blendedTarget, up);
}

glm::mat4 InteractionSystem::animate(
    int id,
    const glm::mat4& model,
    const glm::vec3& pivot
) const
{
    float amount = strength(id);

    if (amount <= 0.0f) {
        return model;
    }

    switch (objects[id].reaction) {
    case Reaction::Rock: {
        // swing up to 14 degrees each way
        float angle = 14.0f * amount * std::sin(timer * 5.0f);
        return rotateAround(model, pivot, angle, glm::vec3(1, 0, 0));
    }

    case Reaction::Spin: {
        // one full turn, ends where it started
        float progress = glm::smoothstep(
            moveInTime, moveInTime + showTime, timer
        );
        return rotateAround(model, pivot, 360.0f * progress, up);
    }

    case Reaction::Float: {
        // rise up then bob
        float height = 0.35f + 0.05f * std::sin(timer * 4.0f);
        return glm::translate(model, glm::vec3(0.0f, height * amount, 0.0f));
    }

    case Reaction::Grow: {
        float size = 1.0f + 0.35f * amount;
        return glm::scale(model, glm::vec3(size));
    }

    case Reaction::Open: {
        // swing the lid open around its hinge
        return rotateAround(model, pivot, -75.0f * amount, glm::vec3(1, 0, 0));
    }

    case Reaction::Glow:
        // glow only changes colour (see glow())
        return model;
    }

    return model;
}

glm::vec3 InteractionSystem::glow(int id) const
{
    float amount = strength(id);

    if (amount <= 0.0f || objects[id].reaction != Reaction::Glow) {
        return glm::vec3(0.0f);
    }

    // slight flicker like a flame
    float flicker = 0.85f + 0.15f * std::sin(timer * 17.0f);

    return objects[id].glowColor * amount * flicker;
}
