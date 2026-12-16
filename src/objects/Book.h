#pragma once

#include "Mesh.h"
#include "SceneObject.h"
#include "Texture.h"

#include <glm/glm.hpp>

// One book: a pale page block (sheet edges from the pages texture) between two covers and a spine
// of the cover color.
// size = (thickness, height, depth) of the book; the spine faces +Z.
// Standing: on its bottom edge. Lying: on a cover, its top toward -X.
// The origin is the middle of the book's bottom (where it rests).
class Book : public SceneObject {
public:
    enum class Pose { Standing, Lying };

    Book(const Mesh& box, const Texture& pages, const glm::vec3& size, const glm::vec3& coverColor, Pose pose,
         const glm::mat4& transform);
};
