#pragma once

// Scene 2: the haunted bedroom.
//
// The room holds nine downloaded models (none of them appear in the
// study) plus a hand-made floor and walls. Two of them can be
// interacted with by pressing E:
//   - the rocking chair rocks   (rotation)
//   - the lantern glows         (colour change)
// When horror mode is on, the chandelier swings, the rocking chair
// rocks by itself, the wardrobe shudders and the gothic chair creeps
// across the floor.

#include "Interaction.h"
#include "Model.h"

#include <glm/glm.hpp>

class BedroomScene {
public:
    // Loads every model. Throws if one of them is missing, so the
    // caller can carry on without this room instead of crashing.
    BedroomScene();

    // Interactions. Call once per frame after the player has moved.
    void update(
        GLFWwindow* window,
        float deltaTime,
        glm::vec3& playerPosition,
        const glm::vec3& lookDirection
    );

    // Draws the room. `horror` goes from 0 (off) to 1 (fully on).
    void draw(
        GLint modelLocation,
        GLint glowLocation,
        float time,
        float horror
    ) const;

    // The camera for this frame (it glides to an object during a close-up).
    glm::mat4 view(const glm::vec3& eye, const glm::vec3& target) const;

    // Stops the player from walking through the walls.
    void keepInside(glm::vec3& playerPosition) const;

    // Where the player appears when entering the room.
    // True while an interaction close-up is playing.
    bool isBusy() const { return interactions.isBusy(); }

    glm::vec3 startPosition() const;

    // Which way the player looks when entering the room.
    glm::vec3 startDirection() const;

    // Where the warm point light sits (inside the desk lamp's shade).
    glm::vec3 lampPosition() const;

private:
    Model room;          // floor and walls
    Model bed;
    Model nightstand;
    Model deskLamp;
    Model wardrobe;
    Model armchair;
    Model rockingChair;  // interactive: rocks
    Model gothicChair;
    Model lantern;       // interactive: glows
    Model chandelier;

    InteractionSystem interactions;
    int rockingChairId = -1;
    int lanternId = -1;

    // Stands a model on the floor at (x, z).
    // `size` is its longest side in metres, `turn` spins it around
    // (0 means it faces the bedroom door, toward +z).
    glm::mat4 standOnFloor(
        const Model& model, float x, float z, float size, float turn
    ) const;

    // Height of the top surface of a model placed with standOnFloor().
    float topOf(const Model& model, float size) const;
};
