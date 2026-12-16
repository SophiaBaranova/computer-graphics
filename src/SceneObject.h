#pragma once

#include "Material.h"
#include "Mesh.h"

#include <glm/glm.hpp>

#include <memory>
#include <vector>

// One mesh of an object with its material and a transform relative to the object
struct Part {
    const Mesh* mesh;  // owned by Scene (or by the object itself), outlives the Part
    Material material;
    glm::mat4 local;
};

class SceneObject {
public:
    explicit SceneObject(const glm::mat4& transform = glm::mat4(1.0f));
    virtual ~SceneObject() = default;

    SceneObject(const SceneObject&) = delete;
    SceneObject& operator=(const SceneObject&) = delete;

    const glm::mat4& transform() const;
    const std::vector<Part>& parts() const;

protected:
    void addPart(const Mesh& mesh, const Material& material, const glm::mat4& local);
    // For objects whose materials change after they are built
    std::vector<Part>& editableParts();

    // A unit mesh (box, cylinder, sphere) scaled to size and moved to center, in object space
    static glm::mat4 partTransform(const glm::vec3& center, const glm::vec3& size);

    // Keeps a mesh made for this object only (e.g. a rounded box of its own size) and returns it for addPart
    const Mesh& ownMesh(Mesh mesh);

private:
    glm::mat4 objectTransform;
    std::vector<Part> objectParts;
    std::vector<std::unique_ptr<Mesh>> ownedMeshes;  // by pointer, so parts keep valid addresses
};
