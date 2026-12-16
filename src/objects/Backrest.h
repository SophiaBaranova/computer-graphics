#pragma once

#include <glm/glm.hpp>

#include <vector>

// Core outline of a soft backrest seen from the front, for MeshFactory::roundedSlab with the same
// radius: after rounding it is width x height and stands on y = 0. The right top corner is a sloped
// shoulder (a quarter ellipse of shoulderSize, core size); the left one too if leftShoulder,
// otherwise the left side is straight up to the top.
std::vector<glm::vec2> backrestCore(float width, float height, float radius, const glm::vec2& shoulderSize,
                                    bool leftShoulder);
