#pragma once

#include "Light.h"
#include "Mesh.h"
#include "SceneObject.h"
#include "Texture.h"

#include <glm/glm.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

class CeilingLamp;
class ImportedObject;

// Creates and owns the meshes, textures, objects and lights of the room
class Scene {
public:
    Scene();

    // Parts of the objects point to the meshes and textures inside Scene,
    // so it can be neither copied nor moved (no implicit move without a copy)
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    const std::vector<std::unique_ptr<SceneObject>>& objects() const;
    const DirectionalLight& sunLight() const;
    // Bounced light that reaches every surface, independent of the lights: lower while the sun is off
    glm::vec3 ambientLight() const;
    const std::vector<PointLight>& pointLights() const;
    const std::vector<SpotLight>& spotLights() const;

    // Light switches: each flips the enabled state of its lights
    void toggleSun();
    void toggleCeilingLamp(int head);  // 0..2 = heads left to right, the index in spotLights()
    void toggleShelfLights();          // all shelf LEDs together
    // Switches all ceiling lamp heads to the next color preset (warm white, olive, warm pink), on or off
    void cycleCeilingLampColor();
    // Makes the curtain fabric denser (positive) or sheerer (negative); the density stays in 0..1
    void changeCurtainDensity(float delta);
    // Stops or resumes the swinging of the ceiling lamp heads (they stay where they are when stopped)
    void toggleLampSwing();

    // Advances the animations by deltaTime seconds; called once per frame
    void update(float deltaTime);

private:
    const Texture& loadTexture(const std::string& fileName, Texture::Wrap wrap = Texture::Wrap::Repeat);

    // Declared before the objects: destroyed after them, so parts never point to freed resources
    Mesh boxMesh;
    Mesh planeMesh;
    Mesh sphereMesh;
    Mesh cylinderMesh;
    std::map<std::string, Texture> textures;  // by file name; map elements never move
    std::vector<std::unique_ptr<SceneObject>> sceneObjects;
    DirectionalLight sun;
    std::vector<PointLight> pointLightList;  // the shelf LEDs
    std::vector<SpotLight> spotLightList;    // the ceiling lamp heads, in head order
    size_t lampColorIndex = 0;               // into LAMP_COLORS (Scene.cpp)
    CeilingLamp* ceilingLamp = nullptr;      // one of sceneObjects
    bool lampSwinging = true;
    float lampSwingTime = 0.0f;              // seconds of swinging so far; stands still while stopped
    ImportedObject* curtain = nullptr;       // one of sceneObjects
    float curtainDensity = 0.5f;             // 0 = sheer, 0.5 = medium (the start one), 1 = dense
};
