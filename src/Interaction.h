#pragma once

// interaction system for both scenes

#include <glm/glm.hpp>

#include <string>
#include <vector>

struct GLFWwindow;

// ways an object can react
enum class Reaction {
    Rock,   // tilts back and forth            (rotation)
    Spin,   // turns one full circle           (rotation)
    Float,  // rises up and bobs in the air    (translation)
    Grow,   // swells up and shrinks back      (scaling)
    Open,   // lid swings open (rotation around a hinge)
    Glow    // lights up in a colour           (colour change)
};

// one interactive object
struct Interactable {
    std::string name;

    // centre of the object, camera looks here
    glm::vec3 position;

    // how close the player has to be
    float range;

    // how far off to the side it can be (degrees)
    float maxAngle;

    // where the camera goes for the close-up
    glm::vec3 cameraSpot;

    Reaction reaction;

    // only for glow
    glm::vec3 glowColor = glm::vec3(1.0f, 0.55f, 0.2f);
};

class InteractionSystem {
public:
    // adds an object and returns its id
    int add(const Interactable& object);

    // call every frame
    void update(
        GLFWwindow* window,
        float deltaTime,
        glm::vec3& playerPosition,
        const glm::vec3& lookDirection
    );

    // true during a close-up
    bool isBusy() const;

    // camera for current frame
    glm::mat4 view(const glm::vec3& eye, const glm::vec3& target) const;

    // applies the reaction to the model matrix
    // pivot is in model space (e.g. its base)
    glm::mat4 animate(
        int id,
        const glm::mat4& model,
        const glm::vec3& pivot = glm::vec3(0.0f)
    ) const;

    // glow colour (black when not glowing)
    glm::vec3 glow(int id) const;

private:
    std::vector<Interactable> objects;

    int active = -1;            // the object reacting right now, or -1
    float timer = 0.0f;         // seconds since the interaction began
    glm::vec3 standingSpot{0};  // where the player was when it began
    bool keyWasDown = false;

    // 0 = resting, 1 = full reaction
    float strength(int id) const;

    // 0 = normal camera, 1 = at the close-up spot
    float cameraBlend() const;

    // closest object in range, or -1
    int findTarget(
        const glm::vec3& playerPosition,
        const glm::vec3& lookDirection
    ) const;
};
