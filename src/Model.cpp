/**
 * Model — a glTF model loaded by Assimp as a flat list of meshes with their materials.
 * A material keeps the glTF base color, base color texture and alpha mode; the other maps are not used.
 * Reports a broken file, an embedded texture or a model without meshes as std::runtime_error with the path.
 */

#include "Model.h"

#include <assimp/GltfMaterial.h>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <stdexcept>

namespace {

// PreTransformVertices bakes the node transforms into the vertices and merges the meshes by material,
// so the model needs no node hierarchy. No FlipUVs: Assimp's glTF importer already turns the UVs
// to v = 0 at the bottom, which matches the vertical flip in Texture
const unsigned int IMPORT_FLAGS = aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                                  aiProcess_JoinIdenticalVertices | aiProcess_PreTransformVertices;

// See-through (Blend) model surfaces, picked by eye for the curtain fabric (texture alpha 0.16-0.22):
// the share of the light from behind that lights the surface, and an opacity gain that makes the fabric
// 50-65 % opaque while its weave stays in the alpha
const float BLEND_TRANSLUCENCY = 0.6f;
const float BLEND_OPACITY_GAIN = 3.0f;

std::string directoryOf(const std::string& path) {
    const size_t slash = path.find_last_of("/\\");
    if (slash == std::string::npos) {
        return ".";
    }
    return path.substr(0, slash);
}

// Position, normal and the first UV channel of every vertex; (0, 0) UVs if the mesh has none.
std::vector<Vertex> readVertices(const aiMesh& mesh) {
    std::vector<Vertex> vertices;
    vertices.reserve(mesh.mNumVertices);
    for (unsigned int i = 0; i < mesh.mNumVertices; ++i) {
        Vertex vertex{};
        vertex.position = glm::vec3(mesh.mVertices[i].x, mesh.mVertices[i].y, mesh.mVertices[i].z);
        vertex.normal = glm::vec3(mesh.mNormals[i].x, mesh.mNormals[i].y, mesh.mNormals[i].z);
        if (mesh.mTextureCoords[0] != nullptr) {
            vertex.uv = glm::vec2(mesh.mTextureCoords[0][i].x, mesh.mTextureCoords[0][i].y);
        }
        vertices.push_back(vertex);
    }
    return vertices;
}

// Indices of the triangles; points and lines left by the triangulation are skipped.
std::vector<unsigned int> readIndices(const aiMesh& mesh) {
    std::vector<unsigned int> indices;
    indices.reserve(static_cast<size_t>(mesh.mNumFaces) * 3);
    for (unsigned int i = 0; i < mesh.mNumFaces; ++i) {
        const aiFace& face = mesh.mFaces[i];
        if (face.mNumIndices != 3) {
            continue;
        }
        indices.insert(indices.end(), face.mIndices, face.mIndices + 3);
    }
    return indices;
}

// The glTF alpha mode; a material without one is opaque (the glTF default).
AlphaMode readAlphaMode(const aiMaterial& source) {
    aiString mode;
    if (source.Get(AI_MATKEY_GLTF_ALPHAMODE, mode) != AI_SUCCESS) {
        return AlphaMode::Opaque;
    }
    const std::string name = mode.C_Str();
    if (name == "MASK") {
        return AlphaMode::Mask;
    }
    if (name == "BLEND") {
        return AlphaMode::Blend;
    }
    return AlphaMode::Opaque;
}

}

// Reads the file, then converts every mesh with its material.
Model::Model(const std::string& path) {
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(path, IMPORT_FLAGS);
    if (scene == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0 || scene->mRootNode == nullptr) {
        throw std::runtime_error("Cannot load model " + path + ": " + importer.GetErrorString());
    }

    const std::string directory = directoryOf(path);
    modelMeshes.reserve(scene->mNumMeshes);
    modelMaterials.reserve(scene->mNumMeshes);
    for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
        const aiMesh& mesh = *scene->mMeshes[i];
        const std::vector<unsigned int> indices = readIndices(mesh);
        if (indices.empty()) {
            continue;
        }
        modelMeshes.emplace_back(readVertices(mesh), indices);
        modelMaterials.push_back(convertMaterial(*scene->mMaterials[mesh.mMaterialIndex], directory));
    }
    if (modelMeshes.empty()) {
        throw std::runtime_error("Model has no meshes: " + path);
    }
}

const std::vector<Mesh>& Model::meshes() const {
    return modelMeshes;
}

const std::vector<Material>& Model::materials() const {
    return modelMaterials;
}

// Base color (its alpha becomes the opacity), base color texture and alpha mode of a glTF material.
// The finish is left at the default: the object sets it.
Material Model::convertMaterial(const aiMaterial& source, const std::string& directory) {
    Material material;

    aiColor4D baseColor(1.0f, 1.0f, 1.0f, 1.0f);
    if (source.Get(AI_MATKEY_BASE_COLOR, baseColor) != AI_SUCCESS) {
        source.Get(AI_MATKEY_COLOR_DIFFUSE, baseColor);
    }
    material.color = glm::vec3(baseColor.r, baseColor.g, baseColor.b);
    material.opacity = baseColor.a;

    aiString texturePath;
    if (source.GetTexture(aiTextureType_BASE_COLOR, 0, &texturePath) != AI_SUCCESS) {
        source.GetTexture(aiTextureType_DIFFUSE, 0, &texturePath);
    }
    if (texturePath.length > 0) {
        // Assimp names a texture stored inside the model file "*<index>"
        if (texturePath.C_Str()[0] == '*') {
            throw std::runtime_error("Embedded texture in model " + directory +
                                     ": export it as glTF Separate (.gltf + .bin + textures)");
        }
        material.diffuseMap = &loadTexture(directory + "/" + texturePath.C_Str());
    }

    material.alphaMode = readAlphaMode(source);
    source.Get(AI_MATKEY_GLTF_ALPHACUTOFF, material.alphaCutoff);
    // A model mesh overlaps itself (unlike the flat built-in glass), so its transparent layers need depth
    // to be blended in the right order. A see-through model surface is thin fabric (the curtain): lit from
    // behind, it glows, and its very thin texture is made denser
    if (material.alphaMode == AlphaMode::Blend) {
        material.writesDepth = true;
        material.translucency = BLEND_TRANSLUCENCY;
        material.opacity *= BLEND_OPACITY_GAIN;
    }
    return material;
}

// Loads the texture once; materials that share a file get the same texture.
const Texture& Model::loadTexture(const std::string& path) {
    // try_emplace constructs the Texture in place, and only if the path is not in the map yet
    auto entry = textures.try_emplace(path, path).first;
    return entry->second;
}
