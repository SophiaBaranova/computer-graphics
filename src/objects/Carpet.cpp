/**
 * Carpet — a round jute rug, 1 cm thick, so it does not z-fight with the floor. The top is a disk of
 * concentric bands with the weave following the circles, like a coiled rug. Under furniture standing
 * on it the rug is pressed thin, and it rises back to full thickness just outside the line where
 * the furniture comes down to the rug top.
 */

#include "Carpet.h"

#include "MeshFactory.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace {

const float DIAMETER = 3.6f;
const float THICKNESS = 0.01f;
// Still above the floor by enough not to z-fight with it
const float PRESSED_THICKNESS = 0.003f;
// Distance from a footprint over which the rug rises back to full thickness; picked by eye
const float PRESS_FALLOFF = 0.015f;

// Picked by eye
const int BANDS = 12;
// Vertices about 1 cm apart (radially and along the edge), so the short pressed slope
// follows the footprint outline instead of the mesh grid
const int RINGS_PER_BAND = 16;
const int DISK_SEGMENTS = 1024;
const float JUTE_TILE = 0.6f;
const Finish JUTE_FINISH{4.0f, 0.02f};
const float JUTE_BUMP_DEPTH = 0.003f;  // about the height of the weave loops

// Signed distance from a point to a rounded rectangle centered at the origin (negative inside)
float roundedRectDistance(const glm::vec2& point, const glm::vec2& halfSize, float cornerRadius) {
    glm::vec2 outside = glm::abs(point) - (halfSize - cornerRadius);
    return glm::length(glm::max(outside, 0.0f)) + std::min(std::max(outside.x, outside.y), 0.0f) - cornerRadius;
}

// A footprint in the carpet's own space: maps carpet coordinates into the footprint's
struct LocalFootprint {
    glm::mat4 fromCarpet;
    glm::vec2 halfSize;
    float cornerRadius;
};

}

Carpet::Carpet(const Texture& jute, const Texture& juteHeight, const glm::mat4& transform,
               const std::vector<Footprint>& pressedBy)
    : SceneObject(transform) {
    std::vector<LocalFootprint> footprints;
    for (const Footprint& footprint : pressedBy) {
        // A rounded bottom edge only reaches down to the rug top this far inside the outline;
        // the rug is pressed from there, not under the part of the curve that stays above it
        float inset = 0.0f;
        const float edgeRadius = footprint.bottomEdgeRadius;
        if (edgeRadius > THICKNESS) {
            const float rise = edgeRadius - THICKNESS;
            inset = edgeRadius - std::sqrt(edgeRadius * edgeRadius - rise * rise);
        }
        footprints.push_back({glm::inverse(footprint.transform) * transform, footprint.halfSize - inset,
                              std::max(footprint.cornerRadius - inset, 0.0f)});
    }

    // The thinnest the rug gets near any of the footprints
    auto height = [footprints](const glm::vec2& point) {
        float result = THICKNESS;
        for (const LocalFootprint& footprint : footprints) {
            glm::vec4 local = footprint.fromCarpet * glm::vec4(point.x, 0.0f, point.y, 1.0f);
            float distance = roundedRectDistance({local.x, local.z}, footprint.halfSize, footprint.cornerRadius);
            float rise = glm::smoothstep(0.0f, PRESS_FALLOFF, distance);
            result = std::min(result, glm::mix(PRESSED_THICKNESS, THICKNESS, rise));
        }
        return result;
    };

    const Mesh& rug = ownMesh(
        MeshFactory::concentricDisk(DIAMETER / 2.0f, BANDS, RINGS_PER_BAND, DISK_SEGMENTS, JUTE_TILE, height));
    Material weave = texturedMaterial(jute, JUTE_TILE, JUTE_FINISH);
    weave.heightMap = &juteHeight;
    weave.bumpDepth = JUTE_BUMP_DEPTH;
    addPart(rug, weave, glm::mat4(1.0f));
}
