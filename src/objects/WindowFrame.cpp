/**
 * WindowFrame — the window in the right wall: frame, glass and the outdoor view (day / night photo).
 * The frame fills the wall opening and stands half outside the wall plane; the glass is in its middle.
 * The view is one wide photo on a panel 0.8 m outside, far enough to shift a little when the camera moves.
 */

#include "WindowFrame.h"

#include "WindowOpening.h"

#include <glm/gtc/matrix_transform.hpp>

namespace {

// Frame bar width seen from the room, and its depth through the wall (half on each side of the wall plane)
const float FRAME_FACE = 0.06f;
const float FRAME_DEPTH = 0.10f;
const float MULLION_WIDTH = 0.05f;
const int PANE_COUNT = 3;

const float INNER_WIDTH = WindowOpening::WIDTH - 2.0f * FRAME_FACE;
const float INNER_HEIGHT = WindowOpening::HEIGHT - 2.0f * FRAME_FACE;
const float CENTER_Y = WindowOpening::BOTTOM + WindowOpening::HEIGHT / 2.0f;
const float PANE_WIDTH = (INNER_WIDTH - (PANE_COUNT - 1) * MULLION_WIDTH) / PANE_COUNT;

// As in Bookshelf
const float DARK_WOOD_TILE = 0.5f;
const Finish DARK_WOOD_FINISH{32.0f, 0.2f};  // lacquered, slight sheen

// Neutral gray; see-through but visible (with the texture alpha 0.20-0.45 the glass is 16-36 % opaque,
// the smudges show). Small, strong highlights, so the lamps show on the glass. Values picked by eye
const glm::vec3 GLASS_COLOR(0.95f, 0.95f, 0.95f);
const float GLASS_OPACITY = 0.8f;
const float GLASS_TILE = 1.0f;
const Finish GLASS_FINISH{128.0f, 0.8f};

// The photo panel: the whole photo once, in its 3 : 2 proportions. Sideways it covers every view through
// the opening from 1 m inside the room (x within ±6.05). Its bottom is picked by eye, as high as possible
// so the grass at the bottom of the photo shows through the window; it still covers the views from 1 m inside
// with the eyes up to 2.35 m
const float OUTDOOR_DISTANCE = 0.8f;
const float OUTDOOR_WIDTH = 12.1f;
const float OUTDOOR_HEIGHT = OUTDOOR_WIDTH * 2.0f / 3.0f;
const float OUTDOOR_BOTTOM = -1.7f;
const float OUTDOOR_CENTER_Y = OUTDOOR_BOTTOM + OUTDOOR_HEIGHT / 2.0f;

const glm::vec3 AXIS_X(1.0f, 0.0f, 0.0f);
const glm::vec3 AXIS_Z(0.0f, 0.0f, 1.0f);

// The unit box's front face has the texture u (the wood grain) along x: a bar is a box stretched along x,
// and a vertical bar is turned onto y, so the grain always runs along the bar
glm::mat4 horizontalBar(const glm::vec3& center, float length, float width) {
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), center);
    return glm::scale(transform, glm::vec3(length, width, FRAME_DEPTH));
}

glm::mat4 verticalBar(const glm::vec3& center, float length, float width) {
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), center);
    transform = glm::rotate(transform, glm::radians(90.0f), AXIS_Z);
    return glm::scale(transform, glm::vec3(length, width, FRAME_DEPTH));
}

// The unit plane (normal +Y) stood up facing +Z, into the room, with texture v pointing up
glm::mat4 facingRoom(const glm::vec3& center, float width, float height) {
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), center);
    transform = glm::rotate(transform, glm::radians(90.0f), AXIS_X);
    return glm::scale(transform, glm::vec3(width, 1.0f, height));
}

// A photo panel: the photo once, as is (UV 0..1 of the plane)
Material outdoorView(const Texture& photo, Shading shading) {
    Material material;
    material.diffuseMap = &photo;
    material.shading = shading;
    return material;
}

}

// The jambs run the full opening height, the head and the sill fit between them.
WindowFrame::WindowFrame(const Mesh& box, const Mesh& plane, const Texture& darkWood, const Texture& glass,
                         const Texture& outdoorDay, const Texture& outdoorNight, const glm::mat4& transform)
    : SceneObject(transform) {
    const Material jambWood =
        texturedMaterial(darkWood, WindowOpening::HEIGHT, FRAME_FACE, DARK_WOOD_TILE, DARK_WOOD_FINISH);
    const float jambX = WindowOpening::WIDTH / 2.0f - FRAME_FACE / 2.0f;
    addPart(box, jambWood, verticalBar({-jambX, CENTER_Y, 0.0f}, WindowOpening::HEIGHT, FRAME_FACE));
    addPart(box, jambWood, verticalBar({jambX, CENTER_Y, 0.0f}, WindowOpening::HEIGHT, FRAME_FACE));

    const Material railWood = texturedMaterial(darkWood, INNER_WIDTH, FRAME_FACE, DARK_WOOD_TILE, DARK_WOOD_FINISH);
    const float headY = WindowOpening::BOTTOM + WindowOpening::HEIGHT - FRAME_FACE / 2.0f;
    const float sillY = WindowOpening::BOTTOM + FRAME_FACE / 2.0f;
    addPart(box, railWood, horizontalBar({0.0f, headY, 0.0f}, INNER_WIDTH, FRAME_FACE));
    addPart(box, railWood, horizontalBar({0.0f, sillY, 0.0f}, INNER_WIDTH, FRAME_FACE));

    // The panes are equal: the middle one is centered, the mullions are on both sides of it
    const Material mullionWood =
        texturedMaterial(darkWood, INNER_HEIGHT, MULLION_WIDTH, DARK_WOOD_TILE, DARK_WOOD_FINISH);
    const float mullionX = PANE_WIDTH / 2.0f + MULLION_WIDTH / 2.0f;
    addPart(box, mullionWood, verticalBar({-mullionX, CENTER_Y, 0.0f}, INNER_HEIGHT, MULLION_WIDTH));
    addPart(box, mullionWood, verticalBar({mullionX, CENTER_Y, 0.0f}, INNER_HEIGHT, MULLION_WIDTH));

    // In the frame's middle plane: the frame and the mullions hide its edges
    Material glassMaterial = texturedMaterial(glass, INNER_WIDTH, INNER_HEIGHT, GLASS_TILE, GLASS_FINISH);
    glassMaterial.color = GLASS_COLOR;
    glassMaterial.opacity = GLASS_OPACITY;
    addPart(plane, glassMaterial, facingRoom({0.0f, CENTER_Y, 0.0f}, INNER_WIDTH, INNER_HEIGHT));

    // Both photos in the same place; the renderer shows one of them, by the sun state
    const glm::mat4 outdoorLocal =
        facingRoom({0.0f, OUTDOOR_CENTER_Y, -OUTDOOR_DISTANCE}, OUTDOOR_WIDTH, OUTDOOR_HEIGHT);
    addPart(plane, outdoorView(outdoorDay, Shading::OutdoorDay), outdoorLocal);
    addPart(plane, outdoorView(outdoorNight, Shading::OutdoorNight), outdoorLocal);
}
