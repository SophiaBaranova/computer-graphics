#pragma once

#include "Footprint.h"
#include "SceneObject.h"
#include "Texture.h"

#include <glm/glm.hpp>

#include <vector>

// Marble coffee table: a thick top of two connected circles on two round drum legs
class CoffeeTable : public SceneObject {
public:
    CoffeeTable(const Texture& marble, const glm::mat4& transform);

    // The leg outlines on the floor, for the carpet they press down
    static std::vector<Footprint> footprints(const glm::mat4& transform);

    // World transform of an item standing on the table top at (x, z) in table space
    static glm::mat4 onTop(const glm::mat4& transform, float x, float z, float yawDegrees);
};
