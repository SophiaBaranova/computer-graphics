/**
 * SideTable — a dark-wood side table: a dome top (a half-ellipsoid, flat side up) on one thick round leg,
 * a cylinder whose top edge is rounded in to a narrower neck inside the dome. The leg is twice as tall
 * as the top. The leg and the dome are lathe meshes with the grain running along their profiles;
 * the flat top is a thin disk on the dome with the grain running straight across it.
 * Object origin is the leg center on the floor.
 */

#include "SideTable.h"

#include "Arc.h"
#include "MeshFactory.h"

#include <vector>

namespace {

const float HEIGHT = 0.45f;

const float TOP_RADIUS = 0.21f;
// Top : leg = 1 : 2 in height
const float TOP_HEIGHT = HEIGHT / 3.0f;
// The flat top: a thin disk on the dome, for the planar texture mapping of the top face
const float TOP_DISK_THICKNESS = 0.01f;
const float DOME_CENTER_Y = HEIGHT - TOP_DISK_THICKNESS;
const float DOME_BOTTOM_Y = HEIGHT - TOP_HEIGHT;

const float LEG_RADIUS = 0.15f;
// Rounding of the leg's top edge; picked by eye so most of it shows below the dome
const float LEG_SHOULDER_RADIUS = 0.1f;
// The leg reaches into the dome, so its top cap is hidden
const float LEG_TUCK = 0.02f;
const float LEG_HEIGHT = DOME_BOTTOM_Y + LEG_TUCK;

const int LATHE_SEGMENTS = 64;
const int ARC_STEPS = 8;  // per 90°

// As in Armchair
const float DARK_WOOD_TILE = 0.5f;
const Finish DARK_WOOD_FINISH{32.0f, 0.2f};  // lacquered, slight sheen

// Leg profile (r, y) for MeshFactory::lathe, from the bottom center outward and up to the top center.
// The bottom rim is a sharp edge; the shoulder joins the side and the top cap with the same tangent.
std::vector<glm::vec2> legProfile() {
    const float sideTop = LEG_HEIGHT - LEG_SHOULDER_RADIUS;
    std::vector<glm::vec2> profile = {{0.0f, 0.0f}, {LEG_RADIUS, 0.0f}, {LEG_RADIUS, sideTop}};
    appendArc(profile, {LEG_RADIUS - LEG_SHOULDER_RADIUS, sideTop}, glm::vec2(LEG_SHOULDER_RADIUS), 0.0f, 90.0f,
              ARC_STEPS);
    profile.push_back({0.0f, LEG_HEIGHT});
    return profile;
}

// Dome profile: a quarter ellipse from its bottom point up to the widest ring, where it stays open
// (the top disk closes it)
std::vector<glm::vec2> domeProfile() {
    std::vector<glm::vec2> profile = {{0.0f, DOME_BOTTOM_Y}};
    appendArc(profile, {0.0f, DOME_CENTER_Y}, {TOP_RADIUS, DOME_CENTER_Y - DOME_BOTTOM_Y}, -90.0f, 0.0f,
              2 * ARC_STEPS);
    return profile;
}

}

// The lathe meshes have their real size, so they are not moved; only the unit cylinder is scaled.
// The disk's bottom rim lies exactly on the dome's widest ring (both use roundDirection with
// LATHE_SEGMENTS), so there is no crack where they meet.
SideTable::SideTable(const Texture& darkWood, const glm::mat4& transform) : SceneObject(transform) {
    const Material wood = texturedMaterial(darkWood, DARK_WOOD_TILE, DARK_WOOD_FINISH);

    const Mesh& leg = ownMesh(MeshFactory::lathe(legProfile(), LATHE_SEGMENTS, MeshFactory::LatheUAxis::AlongProfile));
    addPart(leg, wood, glm::mat4(1.0f));

    const Mesh& dome = ownMesh(MeshFactory::lathe(domeProfile(), LATHE_SEGMENTS, MeshFactory::LatheUAxis::AlongProfile));
    addPart(dome, wood, glm::mat4(1.0f));

    // The unit cylinder's top cap has planar UVs 0..1 like plane(): the grain runs along X
    const float diameter = 2.0f * TOP_RADIUS;
    const Mesh& disk = ownMesh(MeshFactory::cylinder(LATHE_SEGMENTS));
    addPart(disk, texturedMaterial(darkWood, diameter, diameter, DARK_WOOD_TILE, DARK_WOOD_FINISH),
            partTransform({0.0f, HEIGHT - TOP_DISK_THICKNESS / 2.0f, 0.0f}, {diameter, TOP_DISK_THICKNESS, diameter}));
}

Footprint SideTable::footprint(const glm::mat4& transform) {
    return {glm::vec2(LEG_RADIUS), LEG_RADIUS, 0.0f, transform};
}
