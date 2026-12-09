#include "BedroomScene.h"
#include "Animation.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <filesystem>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

namespace {
    // Same floor height and room size as the study, so the player's
    // eye height feels the same in both rooms.
    const float floorY = -0.65f;
    const float roomSize = 8.0f;        // the room is 8 x 8 metres
    const float wallMargin = 0.4f;      // how close the player may get to a wall

    // Where each piece of furniture stands: x, z on the floor,
    // its longest side in metres, and how much it is turned.
    struct Spot {
        float x, z, size, turn;
    };

    const Spot bedSpot          {  0.0f, -2.8f, 2.3f,    0.0f };
    const Spot nightstandSpot   { -1.5f, -3.6f, 0.7f,    0.0f };
    const Spot wardrobeSpot     { -3.55f,-0.5f, 2.4f,   90.0f };
    const Spot armchairSpot     {  3.3f, -1.2f, 1.0f,  -90.0f };
    const Spot rockingChairSpot {  2.5f,  1.8f, 1.1f, -135.0f };
    const Spot gothicChairSpot  { -2.5f,  2.0f, 1.3f,  135.0f };
    const Spot lanternSpot      {  1.4f, -3.4f, 0.5f,   20.0f };

    const float deskLampSize = 0.65f;
    // The chandelier hangs over the foot of the bed, so the player
    // never walks into it.
    const float chandelierSize = 0.8f;
    const glm::vec3 chandelierHook(0.0f, floorY + 3.2f, -2.3f);  // ceiling height

    // Poly Haven models unzip as  <name>_1k/<name>_1k.gltf  with their
    // images in a "textures" folder next to the .gltf file.
    std::string modelsFolder()
    {
        return std::string(PROJECT_ROOT) + "/assets/models/";
    }

    std::string polyHavenModel(const std::string& name)
    {
        std::string path = modelsFolder() + name + "_1k/" + name + "_1k.gltf";

        if (!fs::exists(path)) {
            throw std::runtime_error(
                "Missing model " + path +
                "\n(download '" + name + "' from polyhaven.com as glTF, 1K)"
            );
        }
        return path;
    }

    // Each model also needs one "backup" colour texture for any part that
    // has no texture of its own. Any of its *_diff_* images will do.
    std::string colourTexture(const std::string& name)
    {
        fs::path folder = modelsFolder() + name + "_1k/textures";

        if (fs::is_directory(folder)) {
            for (const auto& file : fs::directory_iterator(folder)) {
                std::string fileName = file.path().filename().string();

                if (fileName.find("_diff_") != std::string::npos) {
                    return file.path().string();
                }
            }
        }

        throw std::runtime_error(
            "No colour (_diff_) texture found in " + folder.string()
        );
    }

    std::string roomFile(const std::string& fileName)
    {
        return modelsFolder() + "bedroom_room/" + fileName;
    }

    // Sends a model matrix to the shader and draws the model.
    void drawAt(const Model& model, const glm::mat4& matrix, GLint location)
    {
        glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(matrix));
        model.draw();
    }

    // The way a model is facing after being turned by `turn` degrees.
    glm::vec3 facing(float turn)
    {
        float angle = glm::radians(turn);
        return glm::vec3(std::sin(angle), 0.0f, std::cos(angle));
    }
}

BedroomScene::BedroomScene()
    : room(roomFile("bedroom_room.obj"), roomFile("bedroom_floor.jpg")),
      bed(polyHavenModel("GothicBed_01"), colourTexture("GothicBed_01")),
      nightstand(polyHavenModel("ClassicNightstand_01"), colourTexture("ClassicNightstand_01")),
      deskLamp(polyHavenModel("desk_lamp_arm_01"), colourTexture("desk_lamp_arm_01")),
      wardrobe(polyHavenModel("GothicCabinet_01"), colourTexture("GothicCabinet_01")),
      armchair(polyHavenModel("ArmChair_01"), colourTexture("ArmChair_01")),
      rockingChair(polyHavenModel("Rockingchair_01"), colourTexture("Rockingchair_01")),
      gothicChair(polyHavenModel("WoodenChair_01"), colourTexture("WoodenChair_01")),
      lantern(polyHavenModel("Lantern_01"), colourTexture("Lantern_01")),
      chandelier(polyHavenModel("Chandelier_01"), colourTexture("Chandelier_01"))
{
    // The rocking chair: walk up to it and press E to watch it rock.
    // The camera moves in front of the chair, a little above the seat.
    glm::vec3 chairCentre(rockingChairSpot.x, floorY + 0.55f, rockingChairSpot.z);
    glm::vec3 chairFront = facing(rockingChairSpot.turn);

    Interactable chair;
    chair.name = "Rocking chair";
    chair.position = chairCentre;
    chair.range = 2.8f;
    chair.maxAngle = 35.0f;
    chair.cameraSpot = chairCentre + chairFront * 1.8f + glm::vec3(0.0f, 0.5f, 0.0f);
    chair.reaction = Reaction::Rock;
    rockingChairId = interactions.add(chair);

    // The lantern on the floor beside the bed: press E and it lights up.
    glm::vec3 lanternCentre(lanternSpot.x, floorY + 0.25f, lanternSpot.z);

    Interactable light;
    light.name = "Lantern";
    light.position = lanternCentre;
    light.range = 2.5f;
    light.maxAngle = 30.0f;
    light.cameraSpot = lanternCentre + glm::vec3(0.0f, 0.35f, 0.8f);
    light.reaction = Reaction::Glow;
    light.glowColor = glm::vec3(1.4f, 0.75f, 0.25f);  // warm candle light
    lanternId = interactions.add(light);
}

glm::mat4 BedroomScene::standOnFloor(
    const Model& model, float x, float z, float size, float turn
) const
{
    // Every model is loaded with its longest side 2 units long,
    // so to make it `size` metres we scale by size / 2.
    float scale = size / 2.0f;

    // Lift it so its lowest point touches the floor.
    float y = floorY - model.getBottom() * scale;

    glm::mat4 matrix = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
    matrix = glm::rotate(matrix, glm::radians(turn), glm::vec3(0, 1, 0));
    return glm::scale(matrix, glm::vec3(scale));
}

float BedroomScene::topOf(const Model& model, float size) const
{
    // Models are centred, so the top is as far above the middle as the
    // bottom is below it.
    float height = -2.0f * model.getBottom() * (size / 2.0f);
    return floorY + height;
}

void BedroomScene::update(
    GLFWwindow* window,
    float deltaTime,
    glm::vec3& playerPosition,
    const glm::vec3& lookDirection
)
{
    interactions.update(window, deltaTime, playerPosition, lookDirection);
}

glm::mat4 BedroomScene::view(const glm::vec3& eye, const glm::vec3& target) const
{
    return interactions.view(eye, target);
}

void BedroomScene::keepInside(glm::vec3& playerPosition) const
{
    float limit = roomSize / 2.0f - wallMargin;

    playerPosition.x = glm::clamp(playerPosition.x, -limit, limit);
    playerPosition.z = glm::clamp(playerPosition.z, -limit, limit);
}

glm::vec3 BedroomScene::startPosition() const
{
    // By the door, looking into the room.
    return glm::vec3(0.0f, 1.8f, 3.2f);
}

glm::vec3 BedroomScene::startDirection() const
{
    // Looking at the bed, slightly downward.
    return glm::normalize(glm::vec3(0.0f, -0.2f, -1.0f));
}

glm::vec3 BedroomScene::lampPosition() const
{
    float lampTop = topOf(deskLamp, deskLampSize)
                  + (topOf(nightstand, nightstandSpot.size) - floorY);

    return glm::vec3(nightstandSpot.x, lampTop - 0.05f, nightstandSpot.z + 0.1f);
}

void BedroomScene::draw(
    GLint modelLocation,
    GLint glowLocation,
    float time,
    float horror
) const
{
    // Floor and walls: an 8 x 8 metre box.
    drawAt(room, standOnFloor(room, 0.0f, 0.0f, roomSize, 0.0f), modelLocation);

    // Furniture that never moves.
    drawAt(bed, standOnFloor(bed, bedSpot.x, bedSpot.z, bedSpot.size, bedSpot.turn), modelLocation);

    drawAt(
        nightstand,
        standOnFloor(nightstand, nightstandSpot.x, nightstandSpot.z,
                     nightstandSpot.size, nightstandSpot.turn),
        modelLocation
    );

    drawAt(
        armchair,
        standOnFloor(armchair, armchairSpot.x, armchairSpot.z,
                     armchairSpot.size, armchairSpot.turn),
        modelLocation
    );

    // The desk lamp sits on the nightstand: place it on the floor,
    // then lift it by the nightstand's height.
    float nightstandHeight = topOf(nightstand, nightstandSpot.size) - floorY;
    glm::mat4 lampMatrix = standOnFloor(
        deskLamp, nightstandSpot.x, nightstandSpot.z, deskLampSize, 200.0f
    );
    drawAt(deskLamp, slide(lampMatrix, glm::vec3(0.0f, nightstandHeight, 0.0f)), modelLocation);

    // ---- Horror: things start moving on their own ----

    // The wardrobe shudders, as if something inside wants out.
    glm::mat4 wardrobeMatrix = standOnFloor(
        wardrobe, wardrobeSpot.x, wardrobeSpot.z, wardrobeSpot.size, wardrobeSpot.turn
    );
    float shudder = horror * 1.2f * std::sin(time * 23.0f) * std::sin(time * 1.3f);
    wardrobeMatrix = rotateAround(
        wardrobeMatrix, glm::vec3(0.0f, wardrobe.getBottom(), 0.0f),
        shudder, glm::vec3(0, 0, 1)
    );
    drawAt(wardrobe, wardrobeMatrix, modelLocation);

    // The gothic chair slowly slides toward the bed and back.
    glm::mat4 gothicMatrix = standOnFloor(
        gothicChair, gothicChairSpot.x, gothicChairSpot.z,
        gothicChairSpot.size, gothicChairSpot.turn
    );
    float creep = horror * 0.4f * std::sin(time * 0.5f);
    gothicMatrix = slide(gothicMatrix, facing(gothicChairSpot.turn) * creep);
    drawAt(gothicChair, gothicMatrix, modelLocation);

    // The chandelier swings from its hook.
    float chandelierScale = chandelierSize / 2.0f;
    float chandelierTop = -chandelier.getBottom();  // models are centred
    glm::mat4 chandelierMatrix = glm::translate(
        glm::mat4(1.0f),
        chandelierHook - glm::vec3(0.0f, chandelierTop * chandelierScale, 0.0f)
    );
    chandelierMatrix = glm::scale(chandelierMatrix, glm::vec3(chandelierScale));
    float swing = horror * 7.0f * std::sin(time * 1.2f);
    chandelierMatrix = rotateAround(
        chandelierMatrix, glm::vec3(0.0f, chandelierTop, 0.0f),
        swing, glm::vec3(0, 0, 1)
    );
    drawAt(chandelier, chandelierMatrix, modelLocation);

    // ---- The two interactive objects ----

    // Rocking chair: rocks by itself in horror mode, and rocks harder
    // when the player interacts with it. Both rock around its base.
    glm::vec3 chairBase(0.0f, rockingChair.getBottom(), 0.0f);
    glm::mat4 chairMatrix = standOnFloor(
        rockingChair, rockingChairSpot.x, rockingChairSpot.z,
        rockingChairSpot.size, rockingChairSpot.turn
    );
    float ghostRock = horror * 8.0f * std::sin(time * 1.6f);
    chairMatrix = rotateAround(chairMatrix, chairBase, ghostRock, glm::vec3(1, 0, 0));
    chairMatrix = interactions.animate(rockingChairId, chairMatrix, chairBase);
    drawAt(rockingChair, chairMatrix, modelLocation);

    // Lantern: glows when interacted with, and flickers red in horror mode.
    glm::vec3 glow = interactions.glow(lanternId);
    float flicker = 0.5f + 0.5f * std::sin(time * 11.0f) * std::sin(time * 3.7f);
    glow += horror * flicker * glm::vec3(0.8f, 0.05f, 0.02f);

    glUniform3fv(glowLocation, 1, glm::value_ptr(glow));
    drawAt(
        lantern,
        standOnFloor(lantern, lanternSpot.x, lanternSpot.z, lanternSpot.size, lanternSpot.turn),
        modelLocation
    );

    // Switch the glow off again so nothing else lights up.
    glUniform3f(glowLocation, 0.0f, 0.0f, 0.0f);
}
