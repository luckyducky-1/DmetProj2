#pragma once

// haunted bedroom scene

#include "Interaction.h"
#include "Model.h"

#include <glm/glm.hpp>

class BedroomScene {
public:
    // loading models
    BedroomScene();

    // interactions
    void update(
        GLFWwindow* window,
        float deltaTime,
        glm::vec3& playerPosition,
        const glm::vec3& lookDirection
    );

    // drwas roomand furniture
    void draw(
        GLint modelLocation,
        GLint glowLocation,
        float time,
        float horror
    ) const;

    // camera for current frame
    glm::mat4 view(const glm::vec3& eye, const glm::vec3& target) const;

    // stopping player from walking through walls
    void keepInside(glm::vec3& playerPosition) const;

    // players starting pos
    bool isBusy() const { return interactions.isBusy(); }

    glm::vec3 startPosition() const;

    // direction of the player at the start
    glm::vec3 startDirection() const;

    // direction of the lamp on stand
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
    int armchairId = -1;   // spins
    int wardrobeId = -1;   // floats

    // stands a model on the floor at x,z
    glm::mat4 standOnFloor(
        const Model& model, float x, float z, float size, float turn
    ) const;

    // height of top of the model
    float topOf(const Model& model, float size) const;
};
