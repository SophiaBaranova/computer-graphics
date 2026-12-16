/**
 * Pillow — a bouclé ball pillow: one slightly squashed sphere, so it looks soft and resting.
 * Object origin is the bottom contact point.
 */

#include "Pillow.h"

#include <glm/gtc/matrix_transform.hpp>

namespace {

const glm::vec3 SIZE(0.36f, 0.32f, 0.34f);  // X, Y (height), Z

// Picked by eye
const float BOUCLE_TILE = 0.2f;
const Finish BOUCLE_FINISH{6.0f, 0.02f};
const float BOUCLE_BUMP_DEPTH = 0.002f;  // about the height of the loops
// Brightens the cream texture toward white, so it stands out from the plaster walls
const glm::vec3 BOUCLE_TINT(1.2f, 1.2f, 1.25f);

}

// The sphere is turned 90° about X, so its poles (where the texture is least stretched) face
// the front and the back, and the UV seam at its equator runs along the outline seen from the front.
// The turn makes the mesh's Y the depth and its Z the height, so the scale lists them swapped.
Pillow::Pillow(const Mesh& sphere, const Texture& boucle, const Texture& boucleHeight, const glm::mat4& transform)
    : SceneObject(transform) {
    glm::mat4 local = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, SIZE.y / 2.0f, 0.0f));
    local = glm::rotate(local, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    local = glm::scale(local, glm::vec3(SIZE.x, SIZE.z, SIZE.y));

    // The sphere's UVs are in its own units (diameter 1), about SIZE.x metres each
    Material material = texturedMaterial(boucle, SIZE.x, SIZE.x, BOUCLE_TILE, BOUCLE_FINISH);
    material.color = BOUCLE_TINT;
    material.heightMap = &boucleHeight;
    material.bumpDepth = BOUCLE_BUMP_DEPTH;
    addPart(sphere, material, local);
}
