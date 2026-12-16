#pragma once

#include "Material.h"
#include "Mesh.h"
#include "Texture.h"

#include <map>
#include <string>
#include <vector>

struct aiMaterial;

// Model loaded from a glTF file by Assimp: a flat list of meshes, each with its material.
// Textures are files next to the .gltf (glTF Separate export)
class Model {
public:
    explicit Model(const std::string& path);

    // Materials point to the textures inside the model, so it can be neither copied nor moved
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    const std::vector<Mesh>& meshes() const;
    // materials()[i] is the material of meshes()[i]
    const std::vector<Material>& materials() const;

private:
    Material convertMaterial(const aiMaterial& source, const std::string& directory);
    const Texture& loadTexture(const std::string& path);

    // Declared before the materials: destroyed after them, so they never point to freed textures
    std::map<std::string, Texture> textures;  // by path; map elements never move
    std::vector<Mesh> modelMeshes;
    std::vector<Material> modelMaterials;
};
