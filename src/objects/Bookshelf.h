#pragma once

#include "Mesh.h"
#include "SceneObject.h"
#include "Texture.h"

#include <glm/glm.hpp>

// Dark-wood shelves built into the niche (see Niche.h). The origin is the floor point under
// the niche center on the wall face; the shelves go back into -Z
class Bookshelf : public SceneObject {
public:
    Bookshelf(const Mesh& box, const Texture& darkWood, const glm::mat4& transform);

    // World transform of an item standing on shelf (0 = bottom) at x along it, centered in depth
    static glm::mat4 onShelf(const glm::mat4& transform, int shelf, float x, float yawDegrees);

    static constexpr int SHELF_COUNT = 3;
    // Height of the bottom face of shelf (0 = bottom) above the object origin
    static float shelfBottom(int shelf);
};
