#pragma once

#include "Footprint.h"
#include "SceneObject.h"
#include "Texture.h"

#include <glm/glm.hpp>

// Dark-wood side table: a dome top on one round leg
class SideTable : public SceneObject {
public:
    SideTable(const Texture& darkWood, const glm::mat4& transform);

    // The leg outline on the floor, for the carpet it presses down
    static Footprint footprint(const glm::mat4& transform);
};
