#pragma once

#include "Footprint.h"
#include "SceneObject.h"
#include "Texture.h"

#include <glm/glm.hpp>

#include <vector>

// Round jute rug lying on the floor, pressed down where furniture stands on it
class Carpet : public SceneObject {
public:
    Carpet(const Texture& jute, const Texture& juteHeight, const glm::mat4& transform,
           const std::vector<Footprint>& pressedBy);
};
