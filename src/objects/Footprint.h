#pragma once

#include <glm/glm.hpp>

// Rounded rectangle an object stands on: its outline seen from above, centered at the object origin
// in its XZ plane and placed in the world by the object's transform. bottomEdgeRadius is the rounding
// of the object's bottom edges (0 for a straight wall down to the floor): the object curves up away
// from the floor by that much inside the outline.
struct Footprint {
    glm::vec2 halfSize;
    float cornerRadius;
    float bottomEdgeRadius;
    glm::mat4 transform;
};
