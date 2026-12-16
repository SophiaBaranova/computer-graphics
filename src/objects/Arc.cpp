/**
 * Arc — appends elliptic arcs to 2D polylines: the lathe profiles and the plan outlines of the tables.
 */

#include "Arc.h"

#include <cmath>

void appendArc(std::vector<glm::vec2>& points, const glm::vec2& center, const glm::vec2& radii,
               float startDegrees, float endDegrees, int steps) {
    for (int k = 1; k <= steps; ++k) {
        float angle = glm::radians(glm::mix(startDegrees, endDegrees, static_cast<float>(k) / static_cast<float>(steps)));
        points.push_back(center + radii * glm::vec2(std::cos(angle), std::sin(angle)));
    }
}
