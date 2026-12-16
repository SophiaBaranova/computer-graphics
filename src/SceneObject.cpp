/**
 * SceneObject — base class for every object in the room:
 * a list of parts placed relative to the object transform.
 */

#include "SceneObject.h"

#include <glm/gtc/matrix_transform.hpp>

#include <utility>

SceneObject::SceneObject(const glm::mat4& transform)
    : objectTransform(transform) {
}

const glm::mat4& SceneObject::transform() const {
    return objectTransform;
}

const std::vector<Part>& SceneObject::parts() const {
    return objectParts;
}

std::vector<Part>& SceneObject::editableParts() {
    return objectParts;
}

// Adds a part. The mesh is stored by pointer: it is shared and owned by Scene.
void SceneObject::addPart(const Mesh& mesh, const Material& material, const glm::mat4& local) {
    objectParts.push_back({&mesh, material, local});
}

glm::mat4 SceneObject::partTransform(const glm::vec3& center, const glm::vec3& size) {
    return glm::scale(glm::translate(glm::mat4(1.0f), center), size);
}

const Mesh& SceneObject::ownMesh(Mesh mesh) {
    ownedMeshes.push_back(std::make_unique<Mesh>(std::move(mesh)));
    return *ownedMeshes.back();
}
