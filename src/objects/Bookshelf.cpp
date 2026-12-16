/**
 * Bookshelf — three dark-wood boards across the arched niche, the top one just under the spring
 * line of the arch. The boards reach into the niche's sides and back, so their ends are hidden.
 * Object origin is the floor point under the niche center on the wall face, the niche goes into -Z.
 */

#include "Bookshelf.h"

#include "Niche.h"

#include <glm/gtc/matrix_transform.hpp>

#include <array>

namespace {

// Board centers above the floor; the top one under the arch's spring line (Niche::BOTTOM + HEIGHT - WIDTH / 2)
const std::array<float, Bookshelf::SHELF_COUNT> SHELF_Y = {0.95f, 1.35f, 1.75f};
const float SHELF_THICKNESS = 0.04f;
// How far the boards reach into the niche's sides and back (no coplanar faces)
const float SHELF_TUCK = 0.01f;
// The boards' front edges are this far behind the wall face
const float SHELF_FRONT_GAP = 0.02f;

const float SHELF_LENGTH = Niche::WIDTH + 2.0f * SHELF_TUCK;
const float SHELF_BACK_Z = -Niche::DEPTH - SHELF_TUCK;
const float SHELF_FRONT_Z = -SHELF_FRONT_GAP;
const float SHELF_DEPTH = SHELF_FRONT_Z - SHELF_BACK_Z;
const float SHELF_CENTER_Z = (SHELF_FRONT_Z + SHELF_BACK_Z) / 2.0f;

// As in Armchair
const float DARK_WOOD_TILE = 0.5f;
const Finish DARK_WOOD_FINISH{32.0f, 0.2f};  // lacquered, slight sheen

}

// The texture's u (the grain) runs along each board on its top face.
Bookshelf::Bookshelf(const Mesh& box, const Texture& darkWood, const glm::mat4& transform)
    : SceneObject(transform) {
    const Material wood = texturedMaterial(darkWood, SHELF_LENGTH, SHELF_DEPTH, DARK_WOOD_TILE, DARK_WOOD_FINISH);
    for (float y : SHELF_Y) {
        addPart(box, wood, partTransform({0.0f, y, SHELF_CENTER_Z}, {SHELF_LENGTH, SHELF_THICKNESS, SHELF_DEPTH}));
    }
}

glm::mat4 Bookshelf::onShelf(const glm::mat4& transform, int shelf, float x, float yawDegrees) {
    const float shelfTop = SHELF_Y.at(static_cast<size_t>(shelf)) + SHELF_THICKNESS / 2.0f;
    glm::mat4 local = glm::translate(glm::mat4(1.0f), glm::vec3(x, shelfTop, SHELF_CENTER_Z));
    return transform * glm::rotate(local, glm::radians(yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
}

float Bookshelf::shelfBottom(int shelf) {
    return SHELF_Y.at(static_cast<size_t>(shelf)) - SHELF_THICKNESS / 2.0f;
}
