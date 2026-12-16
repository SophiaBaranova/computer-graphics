#pragma once

#include "Texture.h"

#include <glm/glm.hpp>

// How a part reacts to light
enum class Shading {
    Lit,           // Blinn–Phong (opaque or transparent pass)
    LampGlow,      // lamp lens: glows (unlit) while its light is on, lit like any surface when it is off
    OutdoorDay,    // outdoor view photo: unlit, shown only while the sun is on
    OutdoorNight,  // outdoor view photo: unlit, shown only while the sun is off
};

// How the diffuse map's alpha is used (the glTF alpha modes). Values must match lit.frag
enum class AlphaMode {
    Blend = 0,   // alpha × opacity blends with what is behind (transparent pass when below 1)
    Mask = 1,    // cut-out: fragments with alpha below alphaCutoff are dropped, the rest is opaque
    Opaque = 2,  // alpha is ignored
};

// Surface parameters of one part
struct Material {
    glm::vec3 color{1.0f};                  // multiplies the texture color, or the plain color without one
    const Texture* diffuseMap = nullptr;    // owned by Scene; nullptr = plain color
    // Optional height map on the same UVs (white = high), owned by Scene; nullptr = flat surface.
    // Its slopes tilt the lighting normal (bump mapping) and its low places get less ambient light
    const Texture* heightMap = nullptr;
    float bumpDepth = 0.0f;  // metres between height 0 and 1
    // The shared meshes have UV 0..1, so tiling is set per part: uv * uvScale + uvOffset
    glm::vec2 uvScale{1.0f};
    glm::vec2 uvOffset{0.0f};
    // Blinn–Phong highlight: higher shininess = smaller, sharper spot (must be > 0);
    // specularStrength scales the light color in the highlight (0 = fully matte)
    float shininess = 32.0f;
    float specularStrength = 0.1f;
    // Multiplies the diffuse map's alpha (the result is capped at 1); above 1 makes a thin texture denser
    // and keeps its alpha pattern. In Blend mode, below 1 or with a diffuse map that has alpha,
    // the part is drawn in the transparent pass
    float opacity = 1.0f;
    AlphaMode alphaMode = AlphaMode::Blend;
    float alphaCutoff = 0.5f;  // Mask only
    // Transparent pass only: also write depth. For a mesh that overlaps itself (curtain folds): without depth,
    // its triangles are blended in file order, and a far layer drawn later paints over a near one
    bool writesDepth = false;
    // Share of the light on the far side of the surface that passes through it and lights the near side
    // (thin sheer fabric lit from behind). 0 = an ordinary surface, lit only from the side the light is on
    float translucency = 0.0f;
    Shading shading = Shading::Lit;
    int lampIndex = -1;  // LampGlow only: index of the lens's light in Scene::spotLights()
};

// How glossy a surface is (see Material)
struct Finish {
    float shininess;
    float specularStrength;
};

// Repeats the texture once per tileSize metres over a surface of the given size.
inline Material texturedMaterial(const Texture& texture, float surfaceWidth, float surfaceHeight,
                                 float tileSize, const Finish& finish) {
    Material material;
    material.diffuseMap = &texture;
    material.uvScale = glm::vec2(surfaceWidth / tileSize, surfaceHeight / tileSize);
    material.shininess = finish.shininess;
    material.specularStrength = finish.specularStrength;
    return material;
}

// For meshes with UVs in metres (MeshFactory rounded shapes): one texture tile per tileSize metres
inline Material texturedMaterial(const Texture& texture, float tileSize, const Finish& finish) {
    return texturedMaterial(texture, 1.0f, 1.0f, tileSize, finish);
}
