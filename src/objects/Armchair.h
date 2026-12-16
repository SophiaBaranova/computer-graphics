#pragma once

#include "Footprint.h"
#include "SceneObject.h"
#include "Texture.h"

#include <glm/glm.hpp>

// Soft bouclé armchair on a wooden plinth
class Armchair : public SceneObject {
public:
    Armchair(const Texture& boucle, const Texture& boucleHeight, const Texture& darkWood, const glm::mat4& transform);

    // The plinth outline, for the carpet it presses down
    static Footprint footprint(const glm::mat4& transform);
};
