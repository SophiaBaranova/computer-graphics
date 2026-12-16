#pragma once

#include "Footprint.h"
#include "SceneObject.h"
#include "Texture.h"

#include <glm/glm.hpp>

// Olive two-module sofa: soft rounded seat and back cushions, no arms
class Sofa : public SceneObject {
public:
    Sofa(const Texture& fabric, const glm::mat4& transform);

    // The sofa outline on the floor, for the carpet it presses down
    static Footprint footprint(const glm::mat4& transform);
};
