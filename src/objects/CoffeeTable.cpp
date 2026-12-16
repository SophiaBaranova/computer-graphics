/**
 * CoffeeTable — a marble coffee table: a thin top with sharp edges, shaped as two
 * connected circles (the bigger one on the left) joined by smooth concave curves at the front and
 * the back, on two drum legs (lathe meshes, the stone veins running around them), one under each
 * circle center.
 * Object origin is the footprint center on the floor, front faces +Z.
 */

#include "CoffeeTable.h"

#include "Arc.h"
#include "MeshFactory.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace {

const float HEIGHT = 0.42f;

// The two circles of the top (after image.png); the big one is the full table depth
const float BIG_RADIUS = 0.7f;
const float SMALL_RADIUS = 0.56f;
const float CIRCLE_DISTANCE = 1.44f;  // between the centers
const float LENGTH = BIG_RADIUS + CIRCLE_DISTANCE + SMALL_RADIUS;  // X, 2.7 m
// Concave curves joining the circles: a 0.97 m waist. A much smaller radius (a deeper waist) makes
// the flat faces of the top (a fan from the outline's point average) overlap
const float WAIST_RADIUS = 1.31f;
const float BIG_X = -LENGTH / 2.0f + BIG_RADIUS;
const float SMALL_X = LENGTH / 2.0f - SMALL_RADIUS;

// Thin, so the drum legs show clearly under it (as in reference.jpg)
const float TOP_THICKNESS = 0.07f;
const float OUTLINE_STEP = 0.02f;  // metres between the top outline points

// Legs: a flat contact disk, a rounded bottom, a straight side and a narrower rounded top
const float LEG_FLAT_RADIUS = 0.2f;
const float LEG_BOTTOM_RADIUS = 0.15f;
const float LEG_TOP_RADIUS = 0.12f;
const float LEG_OUTER_RADIUS = LEG_FLAT_RADIUS + LEG_BOTTOM_RADIUS;
// The legs reach into the top, so the leg top and the top's underside are not coplanar
const float LEG_TUCK = 0.01f;
const float LEG_HEIGHT = HEIGHT - TOP_THICKNESS + LEG_TUCK;

const int LATHE_SEGMENTS = 64;
const int ARC_STEPS = 8;  // per 90°

// Picked by eye: polished marble, a small bright highlight
const float MARBLE_TILE = 0.8f;
const Finish MARBLE_FINISH{128.0f, 0.6f};

float angleDegrees(const glm::vec2& direction) {
    return glm::degrees(std::atan2(direction.y, direction.x));
}

// Appends a circle arc with a point every OUTLINE_STEP or closer
void appendOutlineArc(std::vector<glm::vec2>& points, const glm::vec2& center, float radius, float startDegrees,
                      float endDegrees) {
    float length = radius * glm::radians(std::abs(endDegrees - startDegrees));
    int steps = static_cast<int>(std::ceil(length / OUTLINE_STEP));
    appendArc(points, center, glm::vec2(radius), startDegrees, endDegrees, steps);
}

// Outline of the top for roundedSlab (plan: x = table X, y = -table Z), counter-clockwise from
// the middle of the back curve, so the side UV seam faces the back. Each concave curve is a circle
// touching both table circles from outside, so the outline is smooth everywhere.
std::vector<glm::vec2> topOutline() {
    const glm::vec2 bigCenter(BIG_X, 0.0f);
    const glm::vec2 smallCenter(SMALL_X, 0.0f);

    // Center of the back curve: BIG_RADIUS + WAIST_RADIUS from the big center and
    // SMALL_RADIUS + WAIST_RADIUS from the small one (the front curve is its mirror)
    const float distance = SMALL_X - BIG_X;
    const float toBig = BIG_RADIUS + WAIST_RADIUS;
    const float toSmall = SMALL_RADIUS + WAIST_RADIUS;
    const float alongAxis = (toBig * toBig - toSmall * toSmall + distance * distance) / (2.0f * distance);
    const glm::vec2 backCenter(BIG_X + alongAxis, std::sqrt(toBig * toBig - alongAxis * alongAxis));
    const glm::vec2 frontCenter(backCenter.x, -backCenter.y);

    // The concave curves go clockwise around their own centers (decreasing angles)
    std::vector<glm::vec2> outline = {backCenter + glm::vec2(0.0f, -WAIST_RADIUS)};
    appendOutlineArc(outline, backCenter, WAIST_RADIUS, -90.0f, angleDegrees(bigCenter - backCenter));
    appendOutlineArc(outline, bigCenter, BIG_RADIUS, angleDegrees(backCenter - bigCenter),
                     360.0f + angleDegrees(frontCenter - bigCenter));
    appendOutlineArc(outline, frontCenter, WAIST_RADIUS, angleDegrees(bigCenter - frontCenter),
                     angleDegrees(smallCenter - frontCenter));
    appendOutlineArc(outline, smallCenter, SMALL_RADIUS, angleDegrees(frontCenter - smallCenter),
                     angleDegrees(backCenter - smallCenter));
    appendOutlineArc(outline, backCenter, WAIST_RADIUS, angleDegrees(smallCenter - backCenter), -90.0f);
    // The last point repeats the first one
    outline.pop_back();
    return outline;
}

// Leg profile (r, y) for MeshFactory::lathe, from the bottom center outward and up to the top center.
// All joins are tangent, so the leg is smooth everywhere.
std::vector<glm::vec2> legProfile() {
    const float sideTop = LEG_HEIGHT - LEG_TOP_RADIUS;
    std::vector<glm::vec2> profile = {{0.0f, 0.0f}, {LEG_FLAT_RADIUS, 0.0f}};
    appendArc(profile, {LEG_FLAT_RADIUS, LEG_BOTTOM_RADIUS}, glm::vec2(LEG_BOTTOM_RADIUS), -90.0f, 0.0f, ARC_STEPS);
    profile.push_back({LEG_OUTER_RADIUS, sideTop});
    appendArc(profile, {LEG_OUTER_RADIUS - LEG_TOP_RADIUS, sideTop}, glm::vec2(LEG_TOP_RADIUS), 0.0f, 90.0f,
              ARC_STEPS);
    profile.push_back({0.0f, LEG_HEIGHT});
    return profile;
}

}

// The meshes have their real size, so the parts are only moved (the top is also laid flat).
CoffeeTable::CoffeeTable(const Texture& marble, const glm::mat4& transform) : SceneObject(transform) {
    const Material stone = texturedMaterial(marble, MARBLE_TILE, MARBLE_FINISH);

    // Radius 0: sharp edges, so one rounding segment is enough
    const Mesh& top = ownMesh(MeshFactory::roundedSlab(topOutline(), TOP_THICKNESS, 0.0f, 1));
    // The slab's +Z face becomes the top, the core's y axis becomes -Z
    glm::mat4 topLocal = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, HEIGHT - TOP_THICKNESS / 2.0f, 0.0f));
    topLocal = glm::rotate(topLocal, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    addPart(top, stone, topLocal);

    const Mesh& leg = ownMesh(MeshFactory::lathe(legProfile(), LATHE_SEGMENTS, MeshFactory::LatheUAxis::Around));
    for (float x : {BIG_X, SMALL_X}) {
        addPart(leg, stone, glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.0f, 0.0f)));
    }
}

std::vector<Footprint> CoffeeTable::footprints(const glm::mat4& transform) {
    std::vector<Footprint> legs;
    for (float x : {BIG_X, SMALL_X}) {
        legs.push_back({glm::vec2(LEG_OUTER_RADIUS), LEG_OUTER_RADIUS, LEG_BOTTOM_RADIUS,
                        transform * glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.0f, 0.0f))});
    }
    return legs;
}

// The top is flat with sharp edges, so an item at HEIGHT rests on it with no gap
glm::mat4 CoffeeTable::onTop(const glm::mat4& transform, float x, float z, float yawDegrees) {
    glm::mat4 local = glm::translate(glm::mat4(1.0f), glm::vec3(x, HEIGHT, z));
    return transform * glm::rotate(local, glm::radians(yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
}
