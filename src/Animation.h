#pragma once

// Small helpers for moving objects around.
// Used by the interaction system and by the horror effect in both scenes.

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>

// Turns a model around a point in its own space, such as its base,
// a hinge, or the hook it hangs from. The pivot is given in the
// model's own (unscaled) coordinates, the same ones getBottom() uses.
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

// Shifts a model by an offset in world space, after everything else.
inline glm::mat4 slide(const glm::mat4& model, const glm::vec3& offset)
{
    return glm::translate(glm::mat4(1.0f), offset) * model;
}

// Horror mode is not just on or off: it fades in and out over about
// a second and a half, so objects drift into motion instead of jumping.
// Returns 0 when fully off and 1 when fully on.
inline float fadeHorror(float current, bool horrorOn, float deltaTime)
{
    float target = horrorOn ? 1.0f : 0.0f;
    float step = deltaTime / 1.5f;

    if (current < target) {
        return std::min(current + step, target);
    }

    return std::max(current - step, target);
}
