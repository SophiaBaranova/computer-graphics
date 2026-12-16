#pragma once

#include "Mesh.h"
#include "SceneObject.h"
#include "Texture.h"

#include <glm/glm.hpp>

// Round bouclé ball pillow; the origin is the point it rests on
class Pillow : public SceneObject {
public:
    Pillow(const Mesh& sphere, const Texture& boucle, const Texture& boucleHeight, const glm::mat4& transform);
};
