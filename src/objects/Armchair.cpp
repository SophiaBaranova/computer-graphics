/**
 * Armchair — a bouclé armchair on a low dark-wood plinth: a rounded seat cushion and
 * a backrest with a sloped shoulder on both top corners (the sofa backrest shape) that goes down
 * to the plinth and swallows the back of the seat. The plinth has the footprint of the seat and
 * the backrest together, with the corners rounded like the seat's.
 * Object origin is the footprint center on the floor, front faces +Z.
 */

#include "Armchair.h"

#include "Backrest.h"
#include "MeshFactory.h"

#include <glm/gtc/matrix_transform.hpp>

#include <vector>

namespace {

const float WIDTH = 0.9f;   // X
const float DEPTH = 0.8f;   // Z

const float BASE_HEIGHT = 0.06f;

// Same seat and total heights as the sofa
const float SEAT_HEIGHT = 0.63f;
// Top and vertical edges of the seat, and the plinth corners, so the seat sides run straight down
// into the plinth. The seat's bottom edges are as round as the backrest's (BACK_RADIUS).
const float SEAT_RADIUS = 0.25f;
// The seat reaches this far into the backrest, so no gap shows under the rounded back edge
const float SEAT_TUCK = 0.15f;

const float BACK_HEIGHT = 1.03f;
const float BACK_DEPTH = 0.25f;
const float BACK_RADIUS = 0.1f;
// Both shoulders, core size; picked by eye
const glm::vec2 BACK_SHOULDER_SIZE(0.25f, 0.45f);
// The seat is 2 cm narrower than the backrest (1 cm per side), so the backrest swallows its back corners
const float SEAT_SIDE_INSET = 0.01f;
// The plinth is as wide as the seat
const float SEAT_WIDTH = WIDTH - 2.0f * SEAT_SIDE_INSET;

const int ROUNDING_SEGMENTS = 8;

// Picked by eye
const float BOUCLE_TILE = 0.2f;
const Finish BOUCLE_FINISH{6.0f, 0.02f};
const float BOUCLE_BUMP_DEPTH = 0.002f;  // about the height of the loops
// Brightens the cream texture toward white, so it stands out from the plaster walls
const glm::vec3 BOUCLE_TINT(1.2f, 1.2f, 1.25f);
const float DARK_WOOD_TILE = 0.5f;
const Finish DARK_WOOD_FINISH{32.0f, 0.2f};  // lacquered, slight sheen

}

// The seat and the backrest stand on the plinth. The rounded meshes have their real size,
// so they are only moved, never scaled.
Armchair::Armchair(const Texture& boucle, const Texture& boucleHeight, const Texture& darkWood,
                   const glm::mat4& transform)
    : SceneObject(transform) {
    const float halfDepth = DEPTH / 2.0f;
    const float baseTop = BASE_HEIGHT;

    Material fabric = texturedMaterial(boucle, BOUCLE_TILE, BOUCLE_FINISH);
    fabric.color = BOUCLE_TINT;
    fabric.heightMap = &boucleHeight;
    fabric.bumpDepth = BOUCLE_BUMP_DEPTH;

    const float backFrontZ = -halfDepth + BACK_DEPTH;
    const float seatBackZ = backFrontZ - SEAT_TUCK;
    const glm::vec3 seatSize(SEAT_WIDTH, SEAT_HEIGHT - baseTop, halfDepth - seatBackZ);
    const Mesh& seat =
        ownMesh(MeshFactory::roundedBlock(seatSize, SEAT_RADIUS, SEAT_RADIUS, BACK_RADIUS, ROUNDING_SEGMENTS));
    glm::vec3 seatCenter(0.0f, baseTop + seatSize.y / 2.0f, (seatBackZ + halfDepth) / 2.0f);
    addPart(seat, fabric, glm::translate(glm::mat4(1.0f), seatCenter));

    const glm::vec3 baseSize(SEAT_WIDTH, BASE_HEIGHT, DEPTH);
    const Mesh& base = ownMesh(MeshFactory::roundedBlock(baseSize, SEAT_RADIUS, 0.0f, 0.0f, ROUNDING_SEGMENTS));
    addPart(base, texturedMaterial(darkWood, DARK_WOOD_TILE, DARK_WOOD_FINISH),
            glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, baseTop / 2.0f, 0.0f)));

    std::vector<glm::vec2> backCore =
        backrestCore(WIDTH, BACK_HEIGHT - baseTop, BACK_RADIUS, BACK_SHOULDER_SIZE, true);
    const Mesh& backrest = ownMesh(MeshFactory::roundedSlab(backCore, BACK_DEPTH, BACK_RADIUS, ROUNDING_SEGMENTS));
    glm::vec3 backrestPosition(0.0f, baseTop, -halfDepth + BACK_DEPTH / 2.0f);
    addPart(backrest, fabric, glm::translate(glm::mat4(1.0f), backrestPosition));
}

Footprint Armchair::footprint(const glm::mat4& transform) {
    return {{SEAT_WIDTH / 2.0f, DEPTH / 2.0f}, SEAT_RADIUS, 0.0f, transform};
}
