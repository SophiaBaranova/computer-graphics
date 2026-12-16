/**
 * Sofa — olive sofa of two modules. Each module is a rounded-box seat and a backrest whose
 * outer top corner slopes down in a wide curve (a rounded shoulder) and whose inner side, where
 * the modules meet, is straight; every edge is rounded. The backrest swallows the back of the seat.
 * Object origin is the footprint center on the floor, front faces +Z.
 */

#include "Sofa.h"

#include "Backrest.h"
#include "MeshFactory.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace {

const float WIDTH = 3.2f;   // X
const float DEPTH = 0.95f;  // Z
// The two modules press into each other, so the rounded ends meet in a shallow seam, not a deep V
const float MODULE_OVERLAP = 0.1f;

// Same seat and total heights as the armchair
const float SEAT_HEIGHT = 0.63f;
const float SEAT_RADIUS = 0.15f;
// The seat reaches this far into the backrest, so no gap shows under the rounded back edge
const float SEAT_TUCK = 0.2f;

const float BACK_HEIGHT = 1.03f;  // 0.4 above the seat
const float BACK_DEPTH = 0.275f;
const float BACK_RADIUS = 0.12f;
// The outer shoulder: this share of the module width wide and this tall (core size). Picked by eye
const float BACK_SHOULDER_SHARE = 0.2f;
const float BACK_SHOULDER_HEIGHT = 0.58f;
// The seat is 2 cm narrower than the backrest, taken from the outer side,
// so the backrest swallows the seat's back corner there
const float SEAT_SIDE_INSET = 0.02f;

const int ROUNDING_SEGMENTS = 8;

// Picked by eye; the texture is already olive, so no tint
const float FABRIC_TILE = 0.4f;
const Finish FABRIC_FINISH{8.0f, 0.03f};

}

// Both modules share one seat mesh and one backrest mesh. The backrest outline has its shoulder
// on the right; the left backrest is turned 180° about Y (the slab is symmetric front to back),
// so its shoulder is on the left and its straight side faces the other module.
// The backrest stands on the floor against the back edge; the seat runs from inside it to the front edge.
Sofa::Sofa(const Texture& fabric, const glm::mat4& transform)
    : SceneObject(transform) {
    const float halfDepth = DEPTH / 2.0f;
    const float moduleWidth = (WIDTH + MODULE_OVERLAP) / 2.0f;
    const float moduleOffset = (moduleWidth - MODULE_OVERLAP) / 2.0f;

    const float backFrontZ = -halfDepth + BACK_DEPTH;
    const float seatBackZ = backFrontZ - SEAT_TUCK;
    const float seatDepth = halfDepth - seatBackZ;
    const glm::vec3 seatSize(moduleWidth - SEAT_SIDE_INSET, SEAT_HEIGHT, seatDepth);
    const glm::vec2 shoulderSize(BACK_SHOULDER_SHARE * moduleWidth, BACK_SHOULDER_HEIGHT);

    const Mesh& seat = ownMesh(MeshFactory::roundedBox(seatSize, SEAT_RADIUS, ROUNDING_SEGMENTS));
    const Mesh& backrest =
        ownMesh(MeshFactory::roundedSlab(backrestCore(moduleWidth, BACK_HEIGHT, BACK_RADIUS, shoulderSize, false),
                                         BACK_DEPTH, BACK_RADIUS, ROUNDING_SEGMENTS));
    const Material material = texturedMaterial(fabric, FABRIC_TILE, FABRIC_FINISH);

    for (float side : {-1.0f, 1.0f}) {
        const float moduleX = side * moduleOffset;
        // The rounded meshes have their real size: only moved, never scaled
        // The inset is taken from the outer side only; the inner ends still meet at the center
        glm::vec3 seatCenter(moduleX - side * SEAT_SIDE_INSET / 2.0f, SEAT_HEIGHT / 2.0f, (seatBackZ + halfDepth) / 2.0f);
        glm::vec3 backrestPosition(moduleX, 0.0f, -halfDepth + BACK_DEPTH / 2.0f);
        glm::mat4 backrestTransform = glm::translate(glm::mat4(1.0f), backrestPosition);
        if (side < 0.0f) {
            backrestTransform = glm::rotate(backrestTransform, glm::pi<float>(), glm::vec3(0.0f, 1.0f, 0.0f));
        }
        addPart(seat, material, glm::translate(glm::mat4(1.0f), seatCenter));
        addPart(backrest, material, backrestTransform);
    }
}

// The whole outline seen from above; the seat's rounding is both the corner and the bottom edge radius
Footprint Sofa::footprint(const glm::mat4& transform) {
    return {{WIDTH / 2.0f, DEPTH / 2.0f}, SEAT_RADIUS, SEAT_RADIUS, transform};
}
