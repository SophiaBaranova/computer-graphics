#pragma once

#include <glm/glm.hpp>

#include <vector>

// Appends the points of an elliptic arc to a 2D polyline (a lathe profile or a plan outline) after its
// start point, which the caller has already added: steps points from startDegrees (exclusive) to
// endDegrees (inclusive). 0° points to +X, 90° to +Y; a decreasing angle goes clockwise.
// Circle: radii.x == radii.y.
void appendArc(std::vector<glm::vec2>& points, const glm::vec2& center, const glm::vec2& radii,
               float startDegrees, float endDegrees, int steps);
