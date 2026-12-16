/**
 * ImportedObject — a room object loaded from a glTF model (plants, curtain, statuettes):
 * one part per model mesh, with the model's material and the finish given by the scene.
 */

#include "ImportedObject.h"

// Loads the model and adds its meshes as parts. The parts point into the model member,
// which lives as long as the object.
ImportedObject::ImportedObject(const std::string& fileName, const Finish& finish, const glm::mat4& transform)
    : SceneObject(transform),
      model(ASSETS_DIR "models/" + fileName) {
    for (size_t i = 0; i < model.meshes().size(); ++i) {
        Material material = model.materials()[i];
        material.shininess = finish.shininess;
        material.specularStrength = finish.specularStrength;
        addPart(model.meshes()[i], material, glm::mat4(1.0f));
    }
}

// Part i is the mesh i of the model, so the model's material i keeps the opacity as loaded.
void ImportedObject::setSeeThrough(float opacityScale, float translucency) {
    std::vector<Part>& parts = editableParts();
    for (size_t i = 0; i < parts.size(); ++i) {
        const Material& loaded = model.materials()[i];
        if (loaded.alphaMode != AlphaMode::Blend) {
            continue;
        }
        parts[i].material.opacity = loaded.opacity * opacityScale;
        parts[i].material.translucency = translucency;
    }
}
