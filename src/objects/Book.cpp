/**
 * Book — a closed book built from four boxes: two covers and a spine of the cover color around
 * a pale page block with the sheet edges on it. The covers stand out past the pages at the top,
 * the bottom and the front edge.
 */

#include "Book.h"

#include <glm/gtc/matrix_transform.hpp>

namespace {

const float COVER_THICKNESS = 0.003f;
const float COVER_OVERHANG = 0.003f;  // past the pages at the top, bottom and front edge

// Picked by eye: matte covers, paper slightly warm
const glm::vec3 PAGES_COLOR(0.93f, 0.90f, 0.82f);
const Finish COVER_FINISH{16.0f, 0.05f};
const Finish PAGES_FINISH{8.0f, 0.02f};

Material plainMaterial(const glm::vec3& color, const Finish& finish) {
    Material material;
    material.color = color;
    material.shininess = finish.shininess;
    material.specularStrength = finish.specularStrength;
    return material;
}

}

// The pieces are built centered at the origin (book space), then moved so the book rests on the origin.
// The covers stop at the spine, so no two faces overlap; the page faces against the covers and
// the spine are hidden inside the book.
Book::Book(const Mesh& box, const Texture& pages, const glm::vec3& size, const glm::vec3& coverColor, Pose pose,
           const glm::mat4& transform)
    : SceneObject(transform) {
    const float thickness = size.x;
    const float height = size.y;
    const float depth = size.z;
    const float cover = COVER_THICKNESS;
    const float overhang = COVER_OVERHANG;

    glm::mat4 bookToObject = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, height / 2.0f, 0.0f));
    if (pose == Pose::Lying) {
        // The thickness axis becomes vertical, the height runs along -X, the spine still faces +Z
        bookToObject = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, thickness / 2.0f, 0.0f));
        bookToObject = glm::rotate(bookToObject, glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    }

    const Material coverMaterial = plainMaterial(coverColor, COVER_FINISH);
    const glm::vec3 coverSize(cover, height, depth - cover);
    addPart(box, coverMaterial,
            bookToObject * partTransform({-thickness / 2.0f + cover / 2.0f, 0.0f, -cover / 2.0f}, coverSize));
    addPart(box, coverMaterial,
            bookToObject * partTransform({thickness / 2.0f - cover / 2.0f, 0.0f, -cover / 2.0f}, coverSize));
    addPart(box, coverMaterial,
            bookToObject * partTransform({0.0f, 0.0f, depth / 2.0f - cover / 2.0f}, {thickness, height, cover}));
    // The box has UV 0..1 on every face, so each visible face of the block shows the whole image once.
    // Its lines run along v, which on the top, bottom and front faces is across the book's thickness axis:
    // parallel to the covers, like the sheets
    Material pagesMaterial = plainMaterial(PAGES_COLOR, PAGES_FINISH);
    pagesMaterial.diffuseMap = &pages;
    addPart(box, pagesMaterial,
            bookToObject * partTransform({0.0f, 0.0f, (overhang - cover) / 2.0f},
                                         {thickness - 2.0f * cover, height - 2.0f * overhang,
                                          depth - cover - overhang}));
}
