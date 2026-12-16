/**
 * Backrest — the outline shared by the sofa and armchair backrests: a flat top that slopes down
 * in a quarter ellipse (a rounded shoulder) into a vertical side.
 */

#include "Backrest.h"

#include <glm/gtc/constants.hpp>

#include <cmath>

namespace {

const int SHOULDER_POINTS = 16;

}

// Counter-clockwise from the bottom middle (so the side UV seam is under the backrest).
// The shoulder meets the vertical side and the flat top with the same tangent, so both joins are smooth.
std::vector<glm::vec2> backrestCore(float width, float height, float radius, const glm::vec2& shoulderSize,
                                    bool leftShoulder) {
    const float halfWidth = width / 2.0f - radius;
    const float bottom = radius;
    const float top = height - radius;
    const glm::vec2 rightCenter(halfWidth - shoulderSize.x, top - shoulderSize.y);

    std::vector<glm::vec2> core = {{0.0f, bottom}, {halfWidth, bottom}, {halfWidth, rightCenter.y}};
    for (int i = 1; i <= SHOULDER_POINTS; ++i) {
        float angle = glm::half_pi<float>() * static_cast<float>(i) / static_cast<float>(SHOULDER_POINTS);
        core.push_back(rightCenter + shoulderSize * glm::vec2(std::cos(angle), std::sin(angle)));
    }

    if (leftShoulder) {
        // Mirror of the right shoulder, walked from the top down
        const glm::vec2 leftCenter(-rightCenter.x, rightCenter.y);
        for (int i = 0; i < SHOULDER_POINTS; ++i) {
            float angle = glm::half_pi<float>() * static_cast<float>(i) / static_cast<float>(SHOULDER_POINTS);
            core.push_back(leftCenter + shoulderSize * glm::vec2(-std::sin(angle), std::cos(angle)));
        }
        core.push_back({-halfWidth, leftCenter.y});
    } else {
        core.push_back({-halfWidth, top});
    }
    core.push_back({-halfWidth, bottom});
    return core;
}
