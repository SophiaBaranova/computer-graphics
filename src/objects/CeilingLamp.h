#pragma once

#include "Mesh.h"
#include "SceneObject.h"

#include <glm/glm.hpp>

#include <vector>

// One head of the track: where it hangs on the rail (world x) and the point it aims at (world space)
struct LampHead {
    float railX;
    glm::vec3 target;
};

// Ceiling track lamp: a black rail along X under the ceiling with spot heads hanging from it,
// each turned toward its target. A head can swing along the rail: it turns about the Z axis through
// its pivot by a swing angle (0 = aimed at the target). The spot lights are created by Scene from
// the same heads, in the same order: the lens of head i stores lampIndex = i
class CeilingLamp : public SceneObject {
public:
    CeilingLamp(const Mesh& box, const Mesh& cylinder, float railStartX, float railEndX, float railZ,
                const std::vector<LampHead>& heads);

    // Turns head i (index in the constructor's heads) to swingAngle radians from its target direction
    void swingHead(size_t head, float swingAngle);

    // Where the light of a head comes out (just in front of its lens) and the way it shines
    static glm::vec3 lightPosition(float railZ, const LampHead& head, float swingAngle = 0.0f);
    static glm::vec3 lightDirection(float railZ, const LampHead& head, float swingAngle = 0.0f);

private:
    // Indices in parts() of the parts that turn with a head
    struct HeadParts {
        size_t body;
        size_t lens;
    };

    // Part transforms of a head turned by aimed (a transform about its pivot)
    static glm::mat4 bodyTransform(const glm::mat4& aimed);
    static glm::mat4 lensTransform(const glm::mat4& aimed);

    float railZ;
    std::vector<LampHead> heads;
    std::vector<HeadParts> headParts;  // in head order
};
