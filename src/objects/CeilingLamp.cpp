/**
 * CeilingLamp — a track lamp: a thin black rail fixed to the ceiling and spot heads hanging
 * from it on short stems. Each head is a black cylinder turned about its top toward its target,
 * with a lens at the bottom that glows while the head's light is on. A head can be swung along
 * the rail away from its target direction.
 */

#include "CeilingLamp.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace {

// The ceiling height of Room: the rail is fixed to it. Must change together with Room
const float CEILING_Y = 2.8f;
const float RAIL_SIZE = 0.03f;  // square section
const float RAIL_BOTTOM_Y = CEILING_Y - RAIL_SIZE;
const float STEM_WIDTH = 0.02f;
const float STEM_LENGTH = 0.06f;
// The head turns about the top center of its body, at the bottom of the stem
const float PIVOT_Y = RAIL_BOTTOM_Y - STEM_LENGTH;
const float BODY_DIAMETER = 0.06f;
const float BODY_LENGTH = 0.14f;
// The lens is half sunk into the body's bottom, so its back face never shows
const float LENS_DIAMETER = 0.05f;
const float LENS_THICKNESS = 0.005f;
// The light starts just outside the lens
const float LIGHT_GAP = 0.01f;
const float LIGHT_OFFSET = BODY_LENGTH + LENS_THICKNESS / 2.0f + LIGHT_GAP;

// Picked by eye from reference.jpg: black metal, warm lens
const glm::vec3 METAL_COLOR(0.06f);
const Finish METAL_FINISH{16.0f, 0.1f};
const glm::vec3 LENS_COLOR(1.0f, 0.88f, 0.70f);
const Finish LENS_FINISH{64.0f, 0.3f};  // glass: seen while the light is off

const glm::vec3 DOWN(0.0f, -1.0f, 0.0f);
// The rail runs along X, so a head swinging along it turns about Z
const glm::vec3 SWING_AXIS(0.0f, 0.0f, 1.0f);

glm::vec3 pivot(float railZ, const LampHead& head) {
    return {head.railX, PIVOT_Y, railZ};
}

// Turns -Y (the unit cylinder's axis, pointing down) into direction, about the pivot
glm::mat4 aimAt(const glm::vec3& pivotPoint, const glm::vec3& direction) {
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), pivotPoint);
    glm::vec3 axis = glm::cross(DOWN, direction);
    // A head aimed straight down needs no turn, and its axis would be zero
    if (glm::length(axis) < 1e-6f) {
        return transform;
    }
    float angle = std::acos(std::clamp(glm::dot(DOWN, direction), -1.0f, 1.0f));
    return glm::rotate(transform, angle, glm::normalize(axis));
}

Material plainMaterial(const glm::vec3& color, const Finish& finish) {
    Material material;
    material.color = color;
    material.shininess = finish.shininess;
    material.specularStrength = finish.specularStrength;
    return material;
}

}

// The rail and the stems are placed in world space (identity object transform); each head's parts
// are built along -Y from its pivot and turned toward the target.
CeilingLamp::CeilingLamp(const Mesh& box, const Mesh& cylinder, float railStartX, float railEndX, float railZ,
                         const std::vector<LampHead>& heads)
    : railZ(railZ), heads(heads) {
    const Material metal = plainMaterial(METAL_COLOR, METAL_FINISH);
    const float railLength = railEndX - railStartX;
    addPart(box, metal,
            partTransform({railStartX + railLength / 2.0f, CEILING_Y - RAIL_SIZE / 2.0f, railZ},
                          {railLength, RAIL_SIZE, RAIL_SIZE}));

    for (size_t i = 0; i < heads.size(); ++i) {
        const LampHead& head = heads[i];
        addPart(box, metal,
                partTransform({head.railX, RAIL_BOTTOM_Y - STEM_LENGTH / 2.0f, railZ},
                              {STEM_WIDTH, STEM_LENGTH, STEM_WIDTH}));

        const glm::mat4 aimed = aimAt(pivot(railZ, head), lightDirection(railZ, head));
        HeadParts turning;
        turning.body = parts().size();
        addPart(cylinder, metal, bodyTransform(aimed));

        Material lens = plainMaterial(LENS_COLOR, LENS_FINISH);
        lens.shading = Shading::LampGlow;
        lens.lampIndex = static_cast<int>(i);
        turning.lens = parts().size();
        addPart(cylinder, lens, lensTransform(aimed));
        headParts.push_back(turning);
    }
}

// The head body and the lens, built along -Y from the pivot and turned by aimed.
glm::mat4 CeilingLamp::bodyTransform(const glm::mat4& aimed) {
    return aimed * partTransform({0.0f, -BODY_LENGTH / 2.0f, 0.0f}, {BODY_DIAMETER, BODY_LENGTH, BODY_DIAMETER});
}

glm::mat4 CeilingLamp::lensTransform(const glm::mat4& aimed) {
    return aimed * partTransform({0.0f, -BODY_LENGTH, 0.0f}, {LENS_DIAMETER, LENS_THICKNESS, LENS_DIAMETER});
}

// Re-aims the body and the lens of the head; the stem stays straight.
void CeilingLamp::swingHead(size_t head, float swingAngle) {
    const glm::mat4 aimed = aimAt(pivot(railZ, heads[head]), lightDirection(railZ, heads[head], swingAngle));
    std::vector<Part>& turningParts = editableParts();
    turningParts[headParts[head].body].local = bodyTransform(aimed);
    turningParts[headParts[head].lens].local = lensTransform(aimed);
}

glm::vec3 CeilingLamp::lightPosition(float railZ, const LampHead& head, float swingAngle) {
    return pivot(railZ, head) + lightDirection(railZ, head, swingAngle) * LIGHT_OFFSET;
}

glm::vec3 CeilingLamp::lightDirection(float railZ, const LampHead& head, float swingAngle) {
    const glm::vec3 toTarget = glm::normalize(head.target - pivot(railZ, head));
    const glm::mat3 swing(glm::rotate(glm::mat4(1.0f), swingAngle, SWING_AXIS));
    return swing * toTarget;
}
