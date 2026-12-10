#pragma once

// helpers for moving objects

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>

// rotate a model around a pivot in its own space
inline glm::mat4 rotateAround(
    const glm::mat4& model,
    const glm::vec3& pivot,
    float degrees,
    const glm::vec3& axis
)
{
    glm::mat4 result = glm::translate(model, pivot);
    result = glm::rotate(result, glm::radians(degrees), axis);
    return glm::translate(result, -pivot);
}

// move a model in world space
inline glm::mat4 slide(const glm::mat4& model, const glm::vec3& offset)
{
    return glm::translate(glm::mat4(1.0f), offset) * model;
}

// horror fades in and out, 0 = off, 1 = on
inline float fadeHorror(float current, bool horrorOn, float deltaTime)
{
    float target = horrorOn ? 1.0f : 0.0f;
    float step = deltaTime / 1.5f;

    if (current < target) {
        return std::min(current + step, target);
    }

    return std::max(current - step, target);
}
