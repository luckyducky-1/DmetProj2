#pragma once

// The interaction system shared by both scenes.
//
// How it works:
//   1. A scene registers its interactive objects with add().
//   2. Every frame the scene calls update(). When the player presses E,
//      we look for an object that is close enough AND roughly in front
//      of the player. If there is none, nothing happens.
//   3. The camera glides to that object's close-up spot, the object
//      reacts (rocks, spins, floats, grows or glows), then the camera
//      glides back and the object returns to how it was.
//
// While a close-up is playing the player stays where they were.
//
// Example (this is how the bedroom's lantern is set up):
//
//     Interactable lantern;
//     lantern.name = "Lantern";
//     lantern.position = glm::vec3(1.4f, -0.48f, -3.4f);
//     lantern.range = 2.5f;
//     lantern.maxAngle = 30.0f;
//     lantern.cameraSpot = lantern.position + glm::vec3(0.0f, 0.3f, 0.6f);
//     lantern.reaction = Reaction::Glow;
//     int lanternId = interactions.add(lantern);
//
//     // every frame:
//     interactions.update(window, deltaTime, playerPosition, cameraFront);
//     view = interactions.view(playerPosition, playerPosition + cameraFront);
//     lanternMatrix = interactions.animate(lanternId, lanternMatrix);
//     glUniform3fv(glowLocation, 1, glm::value_ptr(interactions.glow(lanternId)));

#include <glm/glm.hpp>

#include <string>
#include <vector>

struct GLFWwindow;

// The different ways an object can react.
enum class Reaction {
    Rock,   // tilts back and forth            (rotation)
    Spin,   // turns one full circle           (rotation)
    Float,  // rises up and bobs in the air    (translation)
    Grow,   // swells up and shrinks back      (scaling)
    Glow    // lights up in a colour           (colour change)
};

// Everything we need to know about one interactive object.
struct Interactable {
    std::string name;

    // Centre of the object in the world. The camera looks here.
    glm::vec3 position;

    // How close the player has to be (measured along the floor).
    float range;

    // How far off to the side the object may be and still count as
    // "in front of" the player, in degrees.
    float maxAngle;

    // Where the camera sits during the close-up.
    glm::vec3 cameraSpot;

    Reaction reaction;

    // Only used by Glow.
    glm::vec3 glowColor = glm::vec3(1.0f, 0.55f, 0.2f);
};

class InteractionSystem {
public:
    // Registers an object and returns its number, which the scene
    // uses later to ask how the object should look.
    int add(const Interactable& object);

    // Call once per frame, after the player has moved.
    void update(
        GLFWwindow* window,
        float deltaTime,
        glm::vec3& playerPosition,
        const glm::vec3& lookDirection
    );

    // True while a close-up is playing.
    bool isBusy() const;

    // The view matrix for this frame. Give it the normal camera
    // (eye and target). When nothing is happening you get exactly that
    // camera back; during a close-up it glides toward the object.
    glm::mat4 view(const glm::vec3& eye, const glm::vec3& target) const;

    // Applies the object's reaction to its model matrix.
    // The pivot is the point it rocks or spins around, in the model's
    // own coordinates (for example its base).
    glm::mat4 animate(
        int id,
        const glm::mat4& model,
        const glm::vec3& pivot = glm::vec3(0.0f)
    ) const;

    // Extra light to add to the object (black when it is not glowing).
    glm::vec3 glow(int id) const;

private:
    std::vector<Interactable> objects;

    int active = -1;            // the object reacting right now, or -1
    float timer = 0.0f;         // seconds since the interaction began
    glm::vec3 standingSpot{0};  // where the player was when it began
    bool keyWasDown = false;

    // 0 = resting, 1 = full reaction. Only the active object moves.
    float strength(int id) const;

    // 0 = normal camera, 1 = fully at the close-up spot.
    float cameraBlend() const;

    // The closest object the player can interact with, or -1.
    int findTarget(
        const glm::vec3& playerPosition,
        const glm::vec3& lookDirection
    ) const;
};
