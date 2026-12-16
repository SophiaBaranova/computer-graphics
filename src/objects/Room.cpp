/**
 * Room — the living room shell, open at the front like a stage set: floor, back, left and right walls and
 * the ceiling, built from the shared unit plane. The shell is thick: from outside it has flat plaster faces,
 * and at the open front the cut edges of the walls, floor and ceiling are closed by plaster strips.
 * On the back wall's left a wood panel is recessed into it, on its right an arched niche (MeshFactory::arch)
 * is cut into the plaster. The right wall has the window opening (see WindowOpening.h).
 * 1 unit = 1 m, floor at y = 0, room centered on X and Z.
 */

#include "Room.h"

#include "MeshFactory.h"
#include "Niche.h"
#include "WindowOpening.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace {

const float WIDTH = 6.0f;   // X
const float DEPTH = 5.0f;   // Z, inside the room
const float HEIGHT = 2.8f;  // Y

// More than the niche depth, so the outer face and the niche back are apart (no z-fighting)
const float BACK_WALL_THICKNESS = 0.4f;
// The floor, ceiling and side walls reach from the open front to the back wall's outer face
const float SHELL_DEPTH = DEPTH + BACK_WALL_THICKNESS;
const float SHELL_CENTER_Z = -BACK_WALL_THICKNESS / 2.0f;
const float BACK_WALL_Z = -DEPTH / 2.0f;  // the inner face
const float FRONT_Z = DEPTH / 2.0f;       // the open side

// Thickness of the side walls, the floor slab and the ceiling slab, seen at the open front
const float SHELL_THICKNESS = 0.15f;
const float OUTER_WIDTH = WIDTH + 2.0f * SHELL_THICKNESS;
const float OUTER_BOTTOM = -SHELL_THICKNESS;
const float OUTER_TOP = HEIGHT + SHELL_THICKNESS;
const float OUTER_HEIGHT = OUTER_TOP - OUTER_BOTTOM;
const float OUTER_CENTER_Y = (OUTER_BOTTOM + OUTER_TOP) / 2.0f;

// Real-world size of one texture tile, in metres (picked by eye)
const float WOOD_FLOOR_TILE = 1.5f;
const float PLASTER_TILE = 0.8f;
const float WOOD_CEILING_TILE = 1.5f;

// How glossy each surface is; picked by eye
const Finish WOOD_FLOOR_FINISH{32.0f, 0.25f};  // varnished
const Finish PLASTER_FINISH{8.0f, 0.03f};      // matte
const Finish WOOD_CEILING_FINISH{16.0f, 0.05f};

// Shallow plank gaps; picked by eye
const float WOOD_FLOOR_BUMP_DEPTH = 0.0004f;

// The wood panel covers the back wall from its left edge to WOOD_PANEL_RIGHT, set back by half the niche depth
const float WOOD_PANEL_RIGHT = 0.0f;
const float WOOD_PANEL_RECESS = Niche::DEPTH / 2.0f;
const float WOOD_PANEL_TILE = 1.0f;  // 21 boards per tile: about 5 cm boards
const Finish WOOD_PANEL_FINISH{32.0f, 0.15f};  // lacquered
const float WOOD_PANEL_BUMP_DEPTH = 0.005f;    // gaps between the boards; picked by eye

const int ARCH_SEGMENTS = 16;  // per 90°
// Darkens the plaster inside the niche: the opening lets in only part of the light that reaches the wall,
// and there are no shadows to show it. Picked by eye
const glm::vec3 NICHE_INSIDE_TINT(0.8f);

const float NICHE_LEFT = Niche::CENTER_X - Niche::WIDTH / 2.0f;
const float NICHE_RIGHT = Niche::CENTER_X + Niche::WIDTH / 2.0f;
const float NICHE_TOP = Niche::BOTTOM + Niche::HEIGHT;

const float WINDOW_BACK = WindowOpening::CENTER_Z - WindowOpening::WIDTH / 2.0f;
const float WINDOW_FRONT = WindowOpening::CENTER_Z + WindowOpening::WIDTH / 2.0f;
const float WINDOW_TOP = WindowOpening::BOTTOM + WindowOpening::HEIGHT;

// A plaster rectangle of a wall's inner face. "Along" is the position along the wall:
// world x on the back wall, world z on the right wall
struct WallPiece {
    float alongMin;
    float alongMax;
    float yMin;
    float yMax;
};

// The plaster part of the back wall around the niche: left, right, below and above it
const WallPiece PLASTER_PIECES[] = {
    {WOOD_PANEL_RIGHT, NICHE_LEFT, 0.0f, HEIGHT},
    {NICHE_RIGHT, WIDTH / 2.0f, 0.0f, HEIGHT},
    {NICHE_LEFT, NICHE_RIGHT, 0.0f, Niche::BOTTOM},
    {NICHE_LEFT, NICHE_RIGHT, NICHE_TOP, HEIGHT},
};

// The right wall around the window opening: behind, in front of, below and above it
const WallPiece RIGHT_WALL_PIECES[] = {
    {BACK_WALL_Z - BACK_WALL_THICKNESS, WINDOW_BACK, 0.0f, HEIGHT},
    {WINDOW_FRONT, DEPTH / 2.0f, 0.0f, HEIGHT},
    {WINDOW_BACK, WINDOW_FRONT, 0.0f, WindowOpening::BOTTOM},
    {WINDOW_BACK, WINDOW_FRONT, WINDOW_TOP, HEIGHT},
};

// The right wall's outer face around the window opening, as RIGHT_WALL_PIECES, down to the floor slab's
// bottom and up to the ceiling slab's top
const WallPiece RIGHT_OUTER_PIECES[] = {
    {BACK_WALL_Z - BACK_WALL_THICKNESS, WINDOW_BACK, OUTER_BOTTOM, OUTER_TOP},
    {WINDOW_FRONT, FRONT_Z, OUTER_BOTTOM, OUTER_TOP},
    {WINDOW_BACK, WINDOW_FRONT, OUTER_BOTTOM, WindowOpening::BOTTOM},
    {WINDOW_BACK, WINDOW_FRONT, WINDOW_TOP, OUTER_TOP},
};

// The cut edges at the open front (along = world x): left wall, right wall, floor slab, ceiling slab
const WallPiece FRONT_EDGE_PIECES[] = {
    {-OUTER_WIDTH / 2.0f, -WIDTH / 2.0f, 0.0f, HEIGHT},
    {WIDTH / 2.0f, OUTER_WIDTH / 2.0f, 0.0f, HEIGHT},
    {-OUTER_WIDTH / 2.0f, OUTER_WIDTH / 2.0f, OUTER_BOTTOM, 0.0f},
    {-OUTER_WIDTH / 2.0f, OUTER_WIDTH / 2.0f, HEIGHT, OUTER_TOP},
};

const glm::vec3 AXIS_X(1.0f, 0.0f, 0.0f);
const glm::vec3 AXIS_Y(0.0f, 1.0f, 0.0f);

// Floor, ceiling and other horizontal surfaces: the unit plane (normal +Y, 1 x 1 in XZ) scaled to
// sizeX x sizeZ, turned by angleDegrees about X (180° faces it down) and moved to center.
glm::mat4 horizontalTransform(const glm::vec3& center, float angleDegrees, float sizeX, float sizeZ) {
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), center);
    transform = glm::rotate(transform, glm::radians(angleDegrees), AXIS_X);
    return glm::scale(transform, glm::vec3(sizeX, 1.0f, sizeZ));
}

// Walls: Rx(90°) stands the plane up facing +Z with texture V pointing up,
// then the turn about Y faces it into the room. Turning instead of tilting sideways
// keeps the texture upright on every wall.
glm::mat4 wallTransform(const glm::vec3& center, float yawDegrees, float length, float height) {
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), center);
    transform = glm::rotate(transform, glm::radians(yawDegrees), AXIS_Y);
    transform = glm::rotate(transform, glm::radians(90.0f), AXIS_X);
    return glm::scale(transform, glm::vec3(length, 1.0f, height));
}

// Plaster on a piece of a wall: the texture continues as if the wall were one plane
// starting at textureStart (along the wall) and the floor
Material wallPlaster(const Texture& plaster, const WallPiece& piece, float textureStart) {
    Material material = texturedMaterial(plaster, piece.alongMax - piece.alongMin, piece.yMax - piece.yMin,
                                         PLASTER_TILE, PLASTER_FINISH);
    material.uvOffset = glm::vec2(piece.alongMin - textureStart, piece.yMin) / PLASTER_TILE;
    return material;
}

}

// The inner surfaces face into the room, the outer ones out of it. A wall's yaw is the turn
// from facing +Z: back 0°, left +90° (faces +X), right -90° (faces -X); outer faces the opposite.
Room::Room(const Mesh& plane, const Texture& woodFloor, const Texture& woodFloorHeight, const Texture& plaster,
           const Texture& woodCeiling, const Texture& woodPanel, const Texture& woodPanelHeight) {
    const float halfHeight = HEIGHT / 2.0f;

    // The floor texture starts at the front edge, which stays at the front wall
    Material floor = texturedMaterial(woodFloor, WIDTH, SHELL_DEPTH, WOOD_FLOOR_TILE, WOOD_FLOOR_FINISH);
    floor.heightMap = &woodFloorHeight;
    floor.bumpDepth = WOOD_FLOOR_BUMP_DEPTH;
    addPart(plane, floor, horizontalTransform({0.0f, 0.0f, SHELL_CENTER_Z}, 0.0f, WIDTH, SHELL_DEPTH));

    // Turned over, the ceiling texture starts at the back edge, which is BACK_WALL_THICKNESS behind
    // the inner face of the back wall: shift it back, so the texture lines up as on a room-deep ceiling
    Material ceiling = texturedMaterial(woodCeiling, WIDTH, SHELL_DEPTH, WOOD_CEILING_TILE, WOOD_CEILING_FINISH);
    ceiling.uvOffset.y = -BACK_WALL_THICKNESS / WOOD_CEILING_TILE;
    addPart(plane, ceiling, horizontalTransform({0.0f, HEIGHT, SHELL_CENTER_Z}, 180.0f, WIDTH, SHELL_DEPTH));

    Material sideWall = texturedMaterial(plaster, SHELL_DEPTH, HEIGHT, PLASTER_TILE, PLASTER_FINISH);
    addPart(plane, sideWall,
            wallTransform({-WIDTH / 2.0f, halfHeight, SHELL_CENTER_Z}, 90.0f, SHELL_DEPTH, HEIGHT));
    // The right wall's texture starts at the back wall's inner face, as the ceiling's
    for (const WallPiece& piece : RIGHT_WALL_PIECES) {
        glm::vec3 center(WIDTH / 2.0f, (piece.yMin + piece.yMax) / 2.0f, (piece.alongMin + piece.alongMax) / 2.0f);
        addPart(plane, wallPlaster(plaster, piece, BACK_WALL_Z),
                wallTransform(center, -90.0f, piece.alongMax - piece.alongMin, piece.yMax - piece.yMin));
    }
    addOuterShell(plane, plaster);

    // Wood panel, recessed; the extended floor, ceiling and left wall close the recess,
    // a plaster reveal at its right edge faces the panel
    const float panelWidth = WOOD_PANEL_RIGHT + WIDTH / 2.0f;
    const float panelZ = BACK_WALL_Z - WOOD_PANEL_RECESS;
    Material panel = texturedMaterial(woodPanel, panelWidth, HEIGHT, WOOD_PANEL_TILE, WOOD_PANEL_FINISH);
    panel.heightMap = &woodPanelHeight;
    panel.bumpDepth = WOOD_PANEL_BUMP_DEPTH;
    addPart(plane, panel,
            wallTransform({WOOD_PANEL_RIGHT - panelWidth / 2.0f, halfHeight, panelZ}, 0.0f, panelWidth, HEIGHT));
    addPart(plane, texturedMaterial(plaster, WOOD_PANEL_RECESS, HEIGHT, PLASTER_TILE, PLASTER_FINISH),
            wallTransform({WOOD_PANEL_RIGHT, halfHeight, BACK_WALL_Z - WOOD_PANEL_RECESS / 2.0f}, -90.0f,
                          WOOD_PANEL_RECESS, HEIGHT));

    for (const WallPiece& piece : PLASTER_PIECES) {
        glm::vec3 center((piece.alongMin + piece.alongMax) / 2.0f, (piece.yMin + piece.yMax) / 2.0f, BACK_WALL_Z);
        addPart(plane, wallPlaster(plaster, piece, -WIDTH / 2.0f),
                wallTransform(center, 0.0f, piece.alongMax - piece.alongMin, piece.yMax - piece.yMin));
    }

    // The arch meshes' UVs start at the opening's bottom-left corner: shift them to the back wall's texture origin
    const glm::mat4 nicheLocal =
        glm::translate(glm::mat4(1.0f), glm::vec3(Niche::CENTER_X, Niche::BOTTOM, BACK_WALL_Z));
    Material nichePlaster = texturedMaterial(plaster, PLASTER_TILE, PLASTER_FINISH);
    nichePlaster.uvOffset = glm::vec2(NICHE_LEFT + WIDTH / 2.0f, Niche::BOTTOM) / PLASTER_TILE;
    addPart(ownMesh(MeshFactory::archFace(Niche::WIDTH, Niche::HEIGHT, ARCH_SEGMENTS)), nichePlaster, nicheLocal);
    Material nicheInside = nichePlaster;
    nicheInside.color = NICHE_INSIDE_TINT;
    addPart(ownMesh(MeshFactory::arch(Niche::WIDTH, Niche::HEIGHT, Niche::DEPTH, ARCH_SEGMENTS)), nicheInside,
            nicheLocal);
}

// The outside of the shell, all plaster: the outer faces of the walls, the bottom of the floor slab, the top of
// the ceiling slab, the cut edges at the open front and the sides of the window opening through the right wall.
void Room::addOuterShell(const Mesh& plane, const Texture& plaster) {
    const float backOuterZ = BACK_WALL_Z - BACK_WALL_THICKNESS;
    const float outerLeftX = -OUTER_WIDTH / 2.0f;
    const float outerRightX = OUTER_WIDTH / 2.0f;
    const Material endWall = texturedMaterial(plaster, OUTER_WIDTH, OUTER_HEIGHT, PLASTER_TILE, PLASTER_FINISH);
    const Material sideWall = texturedMaterial(plaster, SHELL_DEPTH, OUTER_HEIGHT, PLASTER_TILE, PLASTER_FINISH);
    const Material slab = texturedMaterial(plaster, OUTER_WIDTH, SHELL_DEPTH, PLASTER_TILE, PLASTER_FINISH);

    addPart(plane, endWall, wallTransform({0.0f, OUTER_CENTER_Y, backOuterZ}, 180.0f, OUTER_WIDTH, OUTER_HEIGHT));
    addPart(plane, sideWall,
            wallTransform({outerLeftX, OUTER_CENTER_Y, SHELL_CENTER_Z}, -90.0f, SHELL_DEPTH, OUTER_HEIGHT));
    for (const WallPiece& piece : RIGHT_OUTER_PIECES) {
        glm::vec3 center(outerRightX, (piece.yMin + piece.yMax) / 2.0f, (piece.alongMin + piece.alongMax) / 2.0f);
        addPart(plane, wallPlaster(plaster, piece, backOuterZ),
                wallTransform(center, 90.0f, piece.alongMax - piece.alongMin, piece.yMax - piece.yMin));
    }
    addPart(plane, slab, horizontalTransform({0.0f, OUTER_BOTTOM, SHELL_CENTER_Z}, 180.0f, OUTER_WIDTH, SHELL_DEPTH));
    addPart(plane, slab, horizontalTransform({0.0f, OUTER_TOP, SHELL_CENTER_Z}, 0.0f, OUTER_WIDTH, SHELL_DEPTH));

    for (const WallPiece& piece : FRONT_EDGE_PIECES) {
        glm::vec3 center((piece.alongMin + piece.alongMax) / 2.0f, (piece.yMin + piece.yMax) / 2.0f, FRONT_Z);
        addPart(plane, wallPlaster(plaster, piece, outerLeftX),
                wallTransform(center, 0.0f, piece.alongMax - piece.alongMin, piece.yMax - piece.yMin));
    }

    // Window opening sides, from the inner face of the right wall to its outer face: the sill faces up,
    // the head down, the jambs toward each other
    const float revealX = WIDTH / 2.0f + SHELL_THICKNESS / 2.0f;
    const Material revealAcross =
        texturedMaterial(plaster, SHELL_THICKNESS, WindowOpening::WIDTH, PLASTER_TILE, PLASTER_FINISH);
    const Material revealUp = texturedMaterial(plaster, SHELL_THICKNESS, WindowOpening::HEIGHT, PLASTER_TILE,
                                               PLASTER_FINISH);
    const float revealCenterY = WindowOpening::BOTTOM + WindowOpening::HEIGHT / 2.0f;
    addPart(plane, revealAcross,
            horizontalTransform({revealX, WindowOpening::BOTTOM, WindowOpening::CENTER_Z}, 0.0f, SHELL_THICKNESS,
                                WindowOpening::WIDTH));
    addPart(plane, revealAcross,
            horizontalTransform({revealX, WINDOW_TOP, WindowOpening::CENTER_Z}, 180.0f, SHELL_THICKNESS,
                                WindowOpening::WIDTH));
    addPart(plane, revealUp,
            wallTransform({revealX, revealCenterY, WINDOW_BACK}, 0.0f, SHELL_THICKNESS, WindowOpening::HEIGHT));
    addPart(plane, revealUp,
            wallTransform({revealX, revealCenterY, WINDOW_FRONT}, 180.0f, SHELL_THICKNESS, WindowOpening::HEIGHT));
}
