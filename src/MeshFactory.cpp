/**
 * MeshFactory — builds procedural meshes with normals and UVs.
 */

#include "MeshFactory.h"

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <stdexcept>
#include <vector>

namespace {

// A quad: outward normal n and in-plane axes u, v with u × v = n,
// so the corners below go counter-clockwise when seen from outside
struct QuadFace {
    glm::vec3 normal;
    glm::vec3 u;
    glm::vec3 v;
};

// v is "up" on the side faces, so textures are not upside down
const QuadFace BOX_FACES[] = {
    {{1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}},
    {{-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}},
    {{0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}},
    {{0.0f, -1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
    {{0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
    {{0.0f, 0.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
};

// Same axes as the box top face: counter-clockwise when seen from above
const QuadFace PLANE_FACE = {{0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}};

// Appends a unit quad centered at center: 4 vertices with the face normal and UV 0..1, 2 triangles.
void addQuad(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
             const glm::vec3& center, const QuadFace& face) {
    const glm::vec3& n = face.normal;
    const glm::vec3& u = face.u;
    const glm::vec3& v = face.v;
    unsigned int base = static_cast<unsigned int>(vertices.size());

    vertices.push_back({center + 0.5f * (-u - v), n, {0.0f, 0.0f}});
    vertices.push_back({center + 0.5f * (u - v), n, {1.0f, 0.0f}});
    vertices.push_back({center + 0.5f * (u + v), n, {1.0f, 1.0f}});
    vertices.push_back({center + 0.5f * (-u + v), n, {0.0f, 1.0f}});

    indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
}

// Horizontal unit direction of column i: -Z at i = 0, then toward -X, +Z, +X.
// In this order the side quads are counter-clockwise from outside and u grows to the right.
glm::vec3 roundDirection(int i, int segments) {
    float angle = 2.0f * glm::pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
    return glm::vec3(-std::sin(angle), 0.0f, -std::cos(angle));
}

// A profile point turning more than this is a sharp edge (arcs turn far less per step)
const float LATHE_CREASE_ANGLE = glm::radians(30.0f);

// One ring of the lathe: profile point, its 2D outward normal, distance along the profile
struct LatheRow {
    glm::vec2 point;
    glm::vec2 normal;
    float distance;
};

// Point of a core outline with the outward direction the rounding grows in
struct OutlineSample {
    glm::vec2 point;
    glm::vec2 normal;
};

// Outward normal of the core edge from a to b (the outline is counter-clockwise)
glm::vec2 edgeNormal(const glm::vec2& a, const glm::vec2& b) {
    glm::vec2 direction = glm::normalize(b - a);
    return glm::vec2(direction.y, -direction.x);
}

// Samples the core outline for the rounded side. At a sharp corner the normal turns in steps
// of at most 90° / segments with the point fixed, which rounds the corner like a sphere piece.
// A turn smaller than one step (a point of a smooth curve) gets one sample with the averaged normal.
std::vector<OutlineSample> sampleOutline(const std::vector<glm::vec2>& core, int segments) {
    const size_t count = core.size();
    const float maxStep = glm::half_pi<float>() / static_cast<float>(segments);
    std::vector<OutlineSample> samples;

    for (size_t i = 0; i < count; ++i) {
        const glm::vec2& point = core[i];
        glm::vec2 incoming = edgeNormal(core[(i + count - 1) % count], point);
        glm::vec2 outgoing = edgeNormal(point, core[(i + 1) % count]);
        float cross = incoming.x * outgoing.y - incoming.y * outgoing.x;
        float turn = std::atan2(cross, glm::dot(incoming, outgoing));
        int steps = static_cast<int>(std::ceil(turn / maxStep - 1e-4f));

        if (steps <= 1) {
            samples.push_back({point, glm::normalize(incoming + outgoing)});
            continue;
        }
        for (int k = 0; k <= steps; ++k) {
            float angle = turn * static_cast<float>(k) / static_cast<float>(steps);
            float c = std::cos(angle);
            float s = std::sin(angle);
            samples.push_back({point, {incoming.x * c - incoming.y * s, incoming.x * s + incoming.y * c}});
        }
    }
    return samples;
}

// Vertex rows of the lathe along the profile. An inner point turning more than LATHE_CREASE_ANGLE
// (convex or concave) gets two rows in the same place, with the incoming and the outgoing segment normal:
// a sharp edge. Otherwise one row with the averaged normal: a smooth join.
std::vector<LatheRow> latheRows(const std::vector<glm::vec2>& profile) {
    const size_t last = profile.size() - 1;
    std::vector<LatheRow> rows;
    rows.push_back({profile[0], edgeNormal(profile[0], profile[1]), 0.0f});

    float distance = 0.0f;
    for (size_t k = 1; k < last; ++k) {
        const glm::vec2& point = profile[k];
        distance += glm::length(point - profile[k - 1]);
        glm::vec2 incoming = edgeNormal(profile[k - 1], point);
        glm::vec2 outgoing = edgeNormal(point, profile[k + 1]);
        float cross = incoming.x * outgoing.y - incoming.y * outgoing.x;
        float turn = std::atan2(cross, glm::dot(incoming, outgoing));

        if (std::abs(turn) > LATHE_CREASE_ANGLE) {
            rows.push_back({point, incoming, distance});
            rows.push_back({point, outgoing, distance});
        } else {
            rows.push_back({point, glm::normalize(incoming + outgoing), distance});
        }
    }

    distance += glm::length(profile[last] - profile[last - 1]);
    rows.push_back({profile[last], edgeNormal(profile[last - 1], profile[last]), distance});
    return rows;
}

// Appends a flat face of the slab: the core outline as a fan around its center at depth z
void addSlabFace(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                 const std::vector<glm::vec2>& core, float z, bool facingFront) {
    glm::vec3 normal(0.0f, 0.0f, facingFront ? 1.0f : -1.0f);
    // The back face is seen from behind: mirror u so the texture is not mirrored there
    float uSign = facingFront ? 1.0f : -1.0f;

    glm::vec2 center(0.0f);
    for (const glm::vec2& point : core) {
        center += point;
    }
    center /= static_cast<float>(core.size());

    unsigned int first = static_cast<unsigned int>(vertices.size());
    vertices.push_back({{center, z}, normal, {uSign * center.x, center.y}});
    for (const glm::vec2& point : core) {
        vertices.push_back({{point, z}, normal, {uSign * point.x, point.y}});
    }

    const unsigned int count = static_cast<unsigned int>(core.size());
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int current = first + 1 + i;
        unsigned int next = first + 1 + (i + 1) % count;
        if (facingFront) {
            indices.insert(indices.end(), {first, current, next});
        } else {
            indices.insert(indices.end(), {first, next, current});
        }
    }
}

// One profile row of the rounded slab's side: its angle (-90°..0° on the back half, 0°..90° on
// the front half), the core depth it is swept at and its distance across the side from the back face
struct SlabRow {
    float angle;
    float z;
    float v;
};

// Everything the parts of the slab's side share: the outline samples, the outline length to each
// (measured on the outer outline) and the profile rows from the back face to the front face
struct SlabSweep {
    std::vector<OutlineSample> samples;
    std::vector<float> outlineU;
    std::vector<SlabRow> rows;
    float radius;
};

// How a part of the slab's side lays out its UVs (in metres)
enum class SlabUV {
    // u along the outline, v across it from back to front
    AlongOutline,
    // The face's UVs continued over the edge rounding, as if the rounding were unrolled flat
    // from the face: no seam with the face, and the sphere-piece corners are stretched at most π/2
    // times around instead of squeezed into a point. Assumes a convex outline wherever radius > 0:
    // on a concave curve tighter than radius · π/2 the unrolled rows would cross.
    UnfoldedFromBack,
    UnfoldedFromFront,
};

glm::vec2 slabUV(const SlabSweep& sweep, size_t sample, size_t row, SlabUV layout) {
    const SlabRow& slabRow = sweep.rows[row];
    if (layout == SlabUV::AlongOutline) {
        return {sweep.outlineU[sample], slabRow.v};
    }

    const OutlineSample& outlineSample = sweep.samples[sample];
    const float fromFace = sweep.radius * (glm::half_pi<float>() - std::abs(slabRow.angle));
    glm::vec2 point = outlineSample.point + fromFace * outlineSample.normal;
    // Same axes as addSlabFace
    if (layout == SlabUV::UnfoldedFromBack) {
        return {-point.x, point.y};
    }
    return point;
}

// Appends the side between two profile rows (both included) with its own vertices, so each part
// has its own UV layout
void addSlabSide(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const SlabSweep& sweep,
                 size_t firstRow, size_t lastRow, SlabUV layout) {
    const unsigned int start = static_cast<unsigned int>(vertices.size());
    const unsigned int rows = static_cast<unsigned int>(lastRow - firstRow + 1);
    const unsigned int columns = static_cast<unsigned int>(sweep.samples.size());

    for (size_t s = 0; s < sweep.samples.size(); ++s) {
        const OutlineSample& sample = sweep.samples[s];
        for (size_t k = firstRow; k <= lastRow; ++k) {
            const SlabRow& row = sweep.rows[k];
            glm::vec3 normal(std::cos(row.angle) * sample.normal, std::sin(row.angle));
            glm::vec3 position = glm::vec3(sample.point, row.z) + sweep.radius * normal;
            vertices.push_back({position, normal, slabUV(sweep, s, k, layout)});
        }
    }

    // Column c runs along the outline (counter-clockwise), row k from back to front:
    // outline direction × (+Z) = outward normal, so these quads are counter-clockwise from outside
    for (unsigned int c = 0; c + 1 < columns; ++c) {
        for (unsigned int k = 0; k + 1 < rows; ++k) {
            unsigned int current = start + c * rows + k;
            unsigned int next = current + rows;
            indices.insert(indices.end(), {current, next, next + 1, current, next + 1, current + 1});
        }
    }
}

// Appends a flat cap at height y: a center vertex and a fan of segments triangles.
// facingUp picks the normal (+Y or -Y), the winding and the UV axes (like the box top or bottom).
void addCap(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, int segments, float y,
            bool facingUp) {
    glm::vec3 normal(0.0f, facingUp ? 1.0f : -1.0f, 0.0f);
    unsigned int center = static_cast<unsigned int>(vertices.size());
    vertices.push_back({{0.0f, y, 0.0f}, normal, {0.5f, 0.5f}});

    for (int i = 0; i < segments; ++i) {
        glm::vec3 position = 0.5f * roundDirection(i, segments) + glm::vec3(0.0f, y, 0.0f);
        float v = facingUp ? 0.5f - position.z : 0.5f + position.z;
        vertices.push_back({position, normal, {position.x + 0.5f, v}});
    }

    for (int i = 0; i < segments; ++i) {
        unsigned int current = center + 1 + static_cast<unsigned int>(i);
        unsigned int next = center + 1 + static_cast<unsigned int>((i + 1) % segments);
        if (facingUp) {
            indices.insert(indices.end(), {center, current, next});
        } else {
            indices.insert(indices.end(), {center, next, current});
        }
    }
}
// Point of the block's plan outline: which corner it belongs to (signs of X and Z; X is 0 for
// the back middle) and the outward direction there
struct PlanSample {
    glm::vec2 cornerSign;
    glm::vec2 direction;
};

// Plan outline from the back middle around the four corners (toward -X first, like roundDirection),
// back to the back middle again: the last sample is the seam column.
std::vector<PlanSample> samplePlan(int segments) {
    std::vector<PlanSample> samples;
    samples.push_back({{0.0f, -1.0f}, {0.0f, -1.0f}});
    for (int corner = 0; corner < 4; ++corner) {
        float middle = glm::half_pi<float>() * (static_cast<float>(corner) + 0.5f);
        glm::vec2 sign(-std::sin(middle) < 0.0f ? -1.0f : 1.0f, -std::cos(middle) < 0.0f ? -1.0f : 1.0f);
        for (int step = 0; step <= segments; ++step) {
            float angle = glm::half_pi<float>() *
                          (static_cast<float>(corner) + static_cast<float>(step) / static_cast<float>(segments));
            samples.push_back({sign, {-std::sin(angle), -std::cos(angle)}});
        }
    }
    samples.push_back(samples.front());
    return samples;
}

// One horizontal ring of the block's side: the outline is shrunk by inset, and its normal
// has this vertical part (0 on the straight side, ±1 where the rounding meets the top or bottom)
struct BlockRing {
    float y;
    float inset;
    float normalY;
};

// Plan position of a sample on a ring. The corner centers stay fixed, so the corner radius
// shrinks by the inset, like a sphere piece swept around the corner.
glm::vec2 planPoint(const PlanSample& sample, const glm::vec2& halfSize, float cornerRadius, float inset) {
    return sample.cornerSign * (halfSize - cornerRadius) + (cornerRadius - inset) * sample.direction;
}

// Appends the flat top or bottom: a fan over the ring's outline (without the seam column).
// UV axes are like the box top or bottom, in metres.
void addBlockCap(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                 const std::vector<PlanSample>& samples, const glm::vec2& halfSize, float cornerRadius,
                 const BlockRing& ring, bool facingUp) {
    glm::vec3 normal(0.0f, facingUp ? 1.0f : -1.0f, 0.0f);
    unsigned int center = static_cast<unsigned int>(vertices.size());
    vertices.push_back({{0.0f, ring.y, 0.0f}, normal, {0.0f, 0.0f}});

    const unsigned int count = static_cast<unsigned int>(samples.size() - 1);
    for (unsigned int i = 0; i < count; ++i) {
        glm::vec2 point = planPoint(samples[i], halfSize, cornerRadius, ring.inset);
        float v = facingUp ? -point.y : point.y;
        vertices.push_back({{point.x, ring.y, point.y}, normal, {point.x, v}});
    }

    for (unsigned int i = 0; i < count; ++i) {
        unsigned int current = center + 1 + i;
        unsigned int next = center + 1 + (i + 1) % count;
        if (facingUp) {
            indices.insert(indices.end(), {center, current, next});
        } else {
            indices.insert(indices.end(), {center, next, current});
        }
    }
}

// Everything the parts of the block's side share: the plan samples, the rings from the bottom up,
// the distance up the profile to each ring and along the outline to each sample
struct BlockSweep {
    std::vector<PlanSample> samples;
    std::vector<BlockRing> rings;
    std::vector<float> ringV;
    std::vector<float> outlineU;
    glm::vec2 halfSize;
    float cornerRadius;
};

// How a part of the block's side lays out its UVs (in metres)
enum class BlockUV {
    // u along the outline (measured on the straight side), v up the profile
    AlongOutline,
    // The cap's UVs continued over the edge rounding, as if the rounding were unrolled flat
    // from the cap: no seam with the cap, and the sphere-piece corners are stretched at most π/2
    // times around instead of squeezed into a point
    UnfoldedFromTop,
    UnfoldedFromBottom,
};

glm::vec2 blockUV(const BlockSweep& sweep, size_t sample, size_t ring, BlockUV layout) {
    if (layout == BlockUV::AlongOutline) {
        return {sweep.outlineU[sample], sweep.ringV[ring]};
    }

    const PlanSample& planSample = sweep.samples[sample];
    const size_t capRing = layout == BlockUV::UnfoldedFromTop ? sweep.rings.size() - 1 : 0;
    const float fromCap = std::abs(sweep.ringV[capRing] - sweep.ringV[ring]);
    glm::vec2 point = planPoint(planSample, sweep.halfSize, sweep.cornerRadius, sweep.rings[capRing].inset) +
                      fromCap * planSample.direction;
    // Same axes as addBlockCap
    if (layout == BlockUV::UnfoldedFromTop) {
        return {point.x, -point.y};
    }
    return point;
}

// Appends the side between two rings (both included) with its own vertices, so each part
// has its own UV layout
void addBlockSide(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const BlockSweep& sweep,
                  size_t firstRing, size_t lastRing, BlockUV layout) {
    const unsigned int start = static_cast<unsigned int>(vertices.size());
    const unsigned int rows = static_cast<unsigned int>(lastRing - firstRing + 1);
    const unsigned int columns = static_cast<unsigned int>(sweep.samples.size());

    for (size_t s = 0; s < sweep.samples.size(); ++s) {
        const PlanSample& sample = sweep.samples[s];
        for (size_t k = firstRing; k <= lastRing; ++k) {
            const BlockRing& ring = sweep.rings[k];
            glm::vec2 point = planPoint(sample, sweep.halfSize, sweep.cornerRadius, ring.inset);
            float horizontal = std::sqrt(1.0f - ring.normalY * ring.normalY);
            glm::vec3 normal(horizontal * sample.direction.x, ring.normalY, horizontal * sample.direction.y);
            vertices.push_back({{point.x, ring.y, point.y}, normal, blockUV(sweep, s, k, layout)});
        }
    }

    // Column c runs along the outline, row k upward: these quads are counter-clockwise from outside
    for (unsigned int c = 0; c + 1 < columns; ++c) {
        for (unsigned int k = 0; k + 1 < rows; ++k) {
            unsigned int current = start + c * rows + k;
            unsigned int next = current + rows;
            indices.insert(indices.end(), {current, next, next + 1, current, next + 1, current + 1});
        }
    }
}

// Rings of a quarter-circle edge rounding from the straight side (angle 0) to the flat face (90°),
// added in order of growing y. A zero radius gives coinciding rings: a sharp edge.
void addEdgeRings(std::vector<BlockRing>& rings, float sideEndY, float radius, bool top, int segments) {
    for (int j = 0; j <= segments; ++j) {
        int step = top ? j : segments - j;
        float angle = glm::half_pi<float>() * static_cast<float>(step) / static_cast<float>(segments);
        float sign = top ? 1.0f : -1.0f;
        rings.push_back({sideEndY + sign * radius * std::sin(angle), radius * (1.0f - std::cos(angle)),
                         sign * std::sin(angle)});
    }
}

// Direction from the arch's arc center to arc step `step`: 90° * step / segments from +X toward +Y
glm::vec2 archDirection(int step, int segments) {
    float angle = glm::half_pi<float>() * static_cast<float>(step) / static_cast<float>(segments);
    return glm::vec2(std::cos(angle), std::sin(angle));
}

}

// Each face has its own 4 vertices (own normal and UV), which keeps the edges sharp.
Mesh MeshFactory::box() {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(24);
    indices.reserve(36);

    for (const QuadFace& face : BOX_FACES) {
        addQuad(vertices, indices, 0.5f * face.normal, face);
    }

    return Mesh(vertices, indices);
}

Mesh MeshFactory::plane() {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    addQuad(vertices, indices, glm::vec3(0.0f), PLANE_FACE);
    return Mesh(vertices, indices);
}

// The side and the caps have separate vertices, so the rim stays sharp like a box edge.
Mesh MeshFactory::cylinder(int segments) {
    if (segments < 3) {
        throw std::invalid_argument("MeshFactory::cylinder: segments must be at least 3");
    }

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(4 * (segments + 1));
    indices.reserve(12 * segments);

    // segments + 1 columns: the last one repeats the first with u = 1, so the last strip
    // does not get the whole texture squeezed backward
    for (int i = 0; i <= segments; ++i) {
        glm::vec3 direction = roundDirection(i, segments);
        float u = static_cast<float>(i) / static_cast<float>(segments);
        vertices.push_back({0.5f * direction + glm::vec3(0.0f, -0.5f, 0.0f), direction, {u, 0.0f}});
        vertices.push_back({0.5f * direction + glm::vec3(0.0f, 0.5f, 0.0f), direction, {u, 1.0f}});
    }
    for (int i = 0; i < segments; ++i) {
        unsigned int bottom0 = 2 * static_cast<unsigned int>(i);
        unsigned int top0 = bottom0 + 1;
        unsigned int bottom1 = bottom0 + 2;
        unsigned int top1 = bottom0 + 3;
        indices.insert(indices.end(), {bottom0, bottom1, top1, bottom0, top1, top0});
    }

    addCap(vertices, indices, segments, 0.5f, true);
    addCap(vertices, indices, segments, -0.5f, false);

    return Mesh(vertices, indices);
}

// Two halves, the top one first, each with rows going down; the equator row is repeated, so each
// half has its own UVs. A half's texture is unrolled flat from its pole (the arc from the pole
// becomes the distance from the UV origin): no pinch at the poles, and at most π/2 times stretched
// around, at the equator, where the halves meet in a UV seam. UVs are in the mesh's units, with
// the axes of the box top for the top half and of the box bottom for the bottom one.
// The normal is the direction from the center.
Mesh MeshFactory::sphere(int segments) {
    if (segments < 4) {
        throw std::invalid_argument("MeshFactory::sphere: segments must be at least 4");
    }

    const int halfRings = (segments + 3) / 4;
    const unsigned int columns = static_cast<unsigned int>(segments) + 1;  // seam column repeated, as in cylinder()

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(2 * columns * static_cast<unsigned int>(halfRings + 1));
    indices.reserve(12 * static_cast<size_t>(segments) * static_cast<size_t>(halfRings));

    for (int half = 0; half < 2; ++half) {
        const bool top = half == 0;
        const unsigned int start = static_cast<unsigned int>(vertices.size());

        for (int r = 0; r <= halfRings; ++r) {
            float step = glm::half_pi<float>() * static_cast<float>(r) / static_cast<float>(halfRings);
            float theta = top ? step : glm::half_pi<float>() + step;
            float fromPole = top ? theta : glm::pi<float>() - theta;
            for (int i = 0; i <= segments; ++i) {
                glm::vec3 direction = roundDirection(i, segments);
                glm::vec3 normal(std::sin(theta) * direction.x, std::cos(theta), std::sin(theta) * direction.z);
                glm::vec2 uv = 0.5f * fromPole * glm::vec2(direction.x, top ? -direction.z : direction.z);
                vertices.push_back({0.5f * normal, normal, uv});
            }
        }

        for (int r = 0; r < halfRings; ++r) {
            bool aboveIsPole = top && r == 0;
            bool belowIsPole = !top && r == halfRings - 1;
            for (int i = 0; i < segments; ++i) {
                unsigned int above = start + static_cast<unsigned int>(r) * columns + static_cast<unsigned int>(i);
                unsigned int below = above + columns;
                // At the poles one triangle of the quad has two vertices in the same point: skip it
                if (!belowIsPole) {
                    indices.insert(indices.end(), {below, below + 1, above + 1});
                }
                if (!aboveIsPole) {
                    indices.insert(indices.end(), {below, above + 1, above});
                }
            }
        }
    }

    return Mesh(vertices, indices);
}

// Every profile row becomes a ring of segments + 1 columns (the seam column repeated, as in cylinder()).
// Column i goes around (roundDirection order, tangent a), row k along the profile (tangent t):
// a × t is the outward normal, so the quads below are counter-clockwise from outside.
Mesh MeshFactory::lathe(const std::vector<glm::vec2>& profile, int segments, LatheUAxis uAxis) {
    bool valid = profile.size() >= 2 && segments >= 3;
    for (size_t k = 0; valid && k < profile.size(); ++k) {
        if (profile[k].x < 0.0f || (k > 0 && profile[k] == profile[k - 1])) {
            valid = false;
        }
    }
    if (!valid) {
        throw std::invalid_argument(
            "MeshFactory::lathe: needs 2+ profile points with r >= 0, no equal neighbours, segments >= 3");
    }

    const std::vector<LatheRow> rows = latheRows(profile);
    const unsigned int rowCount = static_cast<unsigned int>(rows.size());
    const unsigned int columns = static_cast<unsigned int>(segments) + 1;

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(rowCount * columns);
    indices.reserve(6 * static_cast<size_t>(segments) * (rowCount - 1));

    float maxRadius = 0.0f;
    for (const glm::vec2& point : profile) {
        maxRadius = std::max(maxRadius, point.x);
    }
    const float circumference = glm::two_pi<float>() * maxRadius;

    for (const LatheRow& row : rows) {
        for (int i = 0; i <= segments; ++i) {
            glm::vec3 direction = roundDirection(i, segments);
            glm::vec3 position(row.point.x * direction.x, row.point.y, row.point.x * direction.z);
            glm::vec3 normal(row.normal.x * direction.x, row.normal.y, row.normal.x * direction.z);
            float around = circumference * static_cast<float>(i) / static_cast<float>(segments);
            // The texture is not mirrored from outside when its u axis × v axis points outward (as a × t).
            // u around: u grows along a, v along t. u along the profile: v must then decrease along a
            glm::vec2 uv(around, row.distance);
            if (uAxis == LatheUAxis::AlongProfile) {
                uv = glm::vec2(row.distance, circumference - around);
            }
            vertices.push_back({position, normal, uv});
        }
    }

    for (unsigned int k = 0; k + 1 < rowCount; ++k) {
        // The two rows of a sharp edge are in the same place: nothing to fill between them
        if (rows[k].point == rows[k + 1].point) {
            continue;
        }
        // On the axis all vertices of a row are one point: the triangle with two of them is empty
        bool currentOnAxis = rows[k].point.x == 0.0f;
        bool nextOnAxis = rows[k + 1].point.x == 0.0f;
        for (unsigned int i = 0; i < static_cast<unsigned int>(segments); ++i) {
            unsigned int current = k * columns + i;
            unsigned int next = current + columns;
            if (!currentOnAxis) {
                indices.insert(indices.end(), {current, current + 1, next + 1});
            }
            if (!nextOnAxis) {
                indices.insert(indices.end(), {current, next + 1, next});
            }
        }
    }

    return Mesh(vertices, indices);
}

// Three pieces with their own vertices, so the edges between them stay sharp: the inner strip (jambs and
// vault), the sill and the back panel.
Mesh MeshFactory::arch(float width, float height, float depth, int segments) {
    const float radius = width / 2.0f;
    if (width <= 0.0f || depth <= 0.0f || height <= radius || segments < 1) {
        throw std::invalid_argument("MeshFactory::arch: needs width > 0, depth > 0, height > width / 2, "
                                    "segments >= 1");
    }

    const float springY = height - radius;
    const glm::vec2 arcCenter(0.0f, springY);
    const int halfTurn = 2 * segments;  // arc steps from 0° to 180°

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    const size_t profileCount = static_cast<size_t>(halfTurn) + 3;
    vertices.reserve(2 * profileCount + 4 + profileCount + 1);
    indices.reserve(6 * (profileCount - 1) + 6 + 3 * profileCount);

    // Inner strip: a profile from the left jamb bottom, up, over the vault and down the right jamb,
    // clockwise seen from the room, extruded from the face to the back. The normals point into the niche;
    // the jambs are tangent to the arc, so they join the vault smoothly.
    std::vector<glm::vec2> profile = {{-radius, 0.0f}, {-radius, springY}};
    std::vector<glm::vec2> profileNormals = {{1.0f, 0.0f}, {1.0f, 0.0f}};
    for (int step = halfTurn - 1; step >= 1; --step) {
        glm::vec2 direction = archDirection(step, segments);
        profile.push_back(arcCenter + radius * direction);
        profileNormals.push_back(-direction);
    }
    profile.insert(profile.end(), {{radius, springY}, {radius, 0.0f}});
    profileNormals.insert(profileNormals.end(), {{-1.0f, 0.0f}, {-1.0f, 0.0f}});

    float distance = 0.0f;
    for (size_t k = 0; k < profile.size(); ++k) {
        if (k > 0) {
            distance += glm::length(profile[k] - profile[k - 1]);
        }
        glm::vec3 normal(profileNormals[k], 0.0f);
        vertices.push_back({glm::vec3(profile[k], 0.0f), normal, {distance, depth}});
        vertices.push_back({glm::vec3(profile[k], -depth), normal, {distance, 0.0f}});
    }
    for (unsigned int k = 0; k + 1 < profile.size(); ++k) {
        unsigned int front = 2 * k;
        unsigned int back = front + 1;
        unsigned int nextFront = front + 2;
        unsigned int nextBack = front + 3;
        indices.insert(indices.end(), {front, back, nextBack, front, nextBack, nextFront});
    }

    // Sill: the same axes as the box top (u = +X, v = -Z)
    unsigned int base = static_cast<unsigned int>(vertices.size());
    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    vertices.push_back({{-radius, 0.0f, 0.0f}, up, {0.0f, 0.0f}});
    vertices.push_back({{radius, 0.0f, 0.0f}, up, {width, 0.0f}});
    vertices.push_back({{radius, 0.0f, -depth}, up, {width, depth}});
    vertices.push_back({{-radius, 0.0f, -depth}, up, {0.0f, depth}});
    indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});

    // Back panel: the opening outline, counter-clockwise from +Z, as a fan around a center point
    const glm::vec3 forward(0.0f, 0.0f, 1.0f);
    std::vector<glm::vec2> outline = {{-radius, 0.0f}, {radius, 0.0f}, {radius, springY}};
    for (int step = 1; step < halfTurn; ++step) {
        outline.push_back(arcCenter + radius * archDirection(step, segments));
    }
    outline.push_back({-radius, springY});

    base = static_cast<unsigned int>(vertices.size());
    const glm::vec2 panelCenter(0.0f, height / 2.0f);
    vertices.push_back({glm::vec3(panelCenter, -depth), forward, panelCenter + glm::vec2(radius, 0.0f)});
    for (const glm::vec2& point : outline) {
        vertices.push_back({glm::vec3(point, -depth), forward, point + glm::vec2(radius, 0.0f)});
    }
    const unsigned int outlineCount = static_cast<unsigned int>(outline.size());
    for (unsigned int i = 0; i < outlineCount; ++i) {
        indices.insert(indices.end(), {base, base + 1 + i, base + 1 + (i + 1) % outlineCount});
    }

    return Mesh(vertices, indices);
}

// A strip between the arc and the width x height rectangle along rays from the arc center; arc step k
// is at the angle 90° * k / segments. Covers only the two spandrels above the spring line.
Mesh MeshFactory::archFace(float width, float height, int segments) {
    const float radius = width / 2.0f;
    if (width <= 0.0f || height <= radius || segments < 2 || segments % 2 != 0) {
        throw std::invalid_argument(
            "MeshFactory::archFace: needs width > 0, height > width / 2, even segments >= 2");
    }

    const glm::vec2 arcCenter(0.0f, height - radius);
    const int halfTurn = 2 * segments;  // arc steps from 0° to 180°
    const glm::vec3 forward(0.0f, 0.0f, 1.0f);

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(2 * (static_cast<size_t>(halfTurn) + 1));
    indices.reserve(6 * static_cast<size_t>(halfTurn));

    // Where the arc touches the rectangle (0°, 90°, 180°) a column has one vertex for both ends
    std::vector<unsigned int> arcIndex;
    std::vector<unsigned int> edgeIndex;
    for (int step = 0; step <= halfTurn; ++step) {
        glm::vec2 direction = archDirection(step, segments);
        glm::vec2 arcPoint = arcCenter + radius * direction;
        unsigned int index = static_cast<unsigned int>(vertices.size());
        vertices.push_back({glm::vec3(arcPoint, 0.0f), forward, arcPoint + glm::vec2(radius, 0.0f)});
        arcIndex.push_back(index);

        if (step == 0 || step == segments || step == halfTurn) {
            edgeIndex.push_back(index);
            continue;
        }
        glm::vec2 edgePoint;
        if (step == segments / 2 || step == 3 * segments / 2) {
            // The 45° and 135° rays hit the top corners: set them exactly, so the wall pieces around meet them
            edgePoint = glm::vec2(direction.x > 0.0f ? radius : -radius, height);
        } else if (std::abs(direction.x) > direction.y) {
            // Below 45° from the spring line the ray hits a side edge
            edgePoint = arcCenter + (radius / std::abs(direction.x)) * direction;
            edgePoint.x = direction.x > 0.0f ? radius : -radius;
        } else {
            edgePoint = arcCenter + (radius / direction.y) * direction;
            edgePoint.y = height;
        }
        edgeIndex.push_back(static_cast<unsigned int>(vertices.size()));
        vertices.push_back({glm::vec3(edgePoint, 0.0f), forward, edgePoint + glm::vec2(radius, 0.0f)});
    }
    for (size_t k = 0; k + 1 < arcIndex.size(); ++k) {
        unsigned int inner = arcIndex[k];
        unsigned int outer = edgeIndex[k];
        unsigned int nextInner = arcIndex[k + 1];
        unsigned int nextOuter = edgeIndex[k + 1];
        // Where the arc touches the rectangle one triangle of the step has two vertices in the same point: skip it
        if (inner != outer) {
            indices.insert(indices.end(), {inner, outer, nextOuter});
        }
        if (nextOuter != nextInner) {
            indices.insert(indices.end(), {inner, nextOuter, nextInner});
        }
    }

    return Mesh(vertices, indices);
}

// The side is a sweep: every outline sample gets a profile across the slab (quarter circle from
// the back face, straight part along the core depth, quarter circle to the front face).
// The front and back faces close it. The straight part of the side has u along the outline and
// v across it from back to front; each rounding continues the UVs of its face (see SlabUV), so
// the texture seams run where the roundings meet the straight part. UVs are in metres.
Mesh MeshFactory::roundedSlab(const std::vector<glm::vec2>& core, float depth, float radius, int segments) {
    if (core.size() < 3 || radius < 0.0f || depth < 2.0f * radius || segments < 1) {
        throw std::invalid_argument(
            "MeshFactory::roundedSlab: needs 3+ core points, radius >= 0, depth >= 2 * radius, segments >= 1");
    }

    const float coreHalfDepth = depth / 2.0f - radius;

    SlabSweep sweep;
    sweep.radius = radius;
    sweep.samples = sampleOutline(core, segments);
    // The seam column repeats the first sample with u = the full outline length, as in cylinder()
    sweep.samples.push_back(sweep.samples.front());

    sweep.outlineU.assign(sweep.samples.size(), 0.0f);
    for (size_t s = 1; s < sweep.samples.size(); ++s) {
        glm::vec2 previous = sweep.samples[s - 1].point + radius * sweep.samples[s - 1].normal;
        glm::vec2 current = sweep.samples[s].point + radius * sweep.samples[s].normal;
        sweep.outlineU[s] = sweep.outlineU[s - 1] + glm::length(current - previous);
    }

    for (int half = 0; half < 2; ++half) {
        float z = half == 0 ? -coreHalfDepth : coreHalfDepth;
        for (int j = 0; j <= segments; ++j) {
            float angle = glm::half_pi<float>() * (static_cast<float>(j) / static_cast<float>(segments) - 1.0f + half);
            float v = radius * (angle + glm::half_pi<float>()) + (half == 0 ? 0.0f : 2.0f * coreHalfDepth);
            sweep.rows.push_back({angle, z, v});
        }
    }

    // Rows 0..segments are the back rounding, the next segments + 1 the front one
    const size_t backSideRow = static_cast<size_t>(segments);
    const size_t frontSideRow = backSideRow + 1;
    const size_t lastRow = sweep.rows.size() - 1;

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(sweep.samples.size() * (sweep.rows.size() + 4) + 2 * (core.size() + 1));

    addSlabSide(vertices, indices, sweep, 0, backSideRow, SlabUV::UnfoldedFromBack);
    addSlabSide(vertices, indices, sweep, backSideRow, frontSideRow, SlabUV::AlongOutline);
    addSlabSide(vertices, indices, sweep, frontSideRow, lastRow, SlabUV::UnfoldedFromFront);

    addSlabFace(vertices, indices, core, coreHalfDepth + radius, true);
    addSlabFace(vertices, indices, core, -coreHalfDepth - radius, false);

    return Mesh(vertices, indices);
}

// The core starts at the bottom middle, so the side seam is on the bottom face.
Mesh MeshFactory::roundedBox(const glm::vec3& size, float radius, int segments) {
    if (size.x <= 2.0f * radius || size.y <= 2.0f * radius) {
        throw std::invalid_argument("MeshFactory::roundedBox: width and height must be more than 2 * radius");
    }

    const float halfX = size.x / 2.0f - radius;
    const float halfY = size.y / 2.0f - radius;
    std::vector<glm::vec2> core = {
        {0.0f, -halfY}, {halfX, -halfY}, {halfX, halfY}, {-halfX, halfY}, {-halfX, -halfY},
    };
    return roundedSlab(core, size.z, radius, segments);
}

// The side is a sweep of rings from the bottom up: the bottom edge rounding, the straight side,
// the top edge rounding. The straight side has u along the outline and v up; each rounding
// continues the UVs of its cap (see BlockUV), so the texture seams run where the roundings
// meet the straight side.
Mesh MeshFactory::roundedBlock(const glm::vec3& size, float cornerRadius, float topRadius, float bottomRadius,
                               int segments) {
    if (topRadius < 0.0f || bottomRadius < 0.0f || segments < 1 || size.y <= topRadius + bottomRadius ||
        cornerRadius < std::max(topRadius, bottomRadius) || std::min(size.x, size.z) < 2.0f * cornerRadius) {
        throw std::invalid_argument("MeshFactory::roundedBlock: needs topRadius, bottomRadius >= 0, "
                                    "height > their sum, cornerRadius >= both, width and depth >= 2 * cornerRadius");
    }

    const float halfHeight = size.y / 2.0f;

    BlockSweep sweep;
    sweep.halfSize = glm::vec2(size.x / 2.0f, size.z / 2.0f);
    sweep.cornerRadius = cornerRadius;
    sweep.samples = samplePlan(segments);
    addEdgeRings(sweep.rings, -halfHeight + bottomRadius, bottomRadius, false, segments);
    addEdgeRings(sweep.rings, halfHeight - topRadius, topRadius, true, segments);

    sweep.ringV.assign(sweep.rings.size(), 0.0f);
    for (size_t k = 1; k < sweep.rings.size(); ++k) {
        glm::vec2 previous(sweep.rings[k - 1].inset, sweep.rings[k - 1].y);
        glm::vec2 current(sweep.rings[k].inset, sweep.rings[k].y);
        sweep.ringV[k] = sweep.ringV[k - 1] + glm::length(current - previous);
    }

    sweep.outlineU.assign(sweep.samples.size(), 0.0f);
    for (size_t s = 1; s < sweep.samples.size(); ++s) {
        glm::vec2 previous = planPoint(sweep.samples[s - 1], sweep.halfSize, cornerRadius, 0.0f);
        glm::vec2 current = planPoint(sweep.samples[s], sweep.halfSize, cornerRadius, 0.0f);
        sweep.outlineU[s] = sweep.outlineU[s - 1] + glm::length(current - previous);
    }

    // addEdgeRings gives segments + 1 rings per rounding: the bottom one ends and the top one
    // starts on the straight side
    const size_t bottomSideRing = static_cast<size_t>(segments);
    const size_t topSideRing = bottomSideRing + 1;
    const size_t lastRing = sweep.rings.size() - 1;

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(sweep.samples.size() * (sweep.rings.size() + 4));

    addBlockSide(vertices, indices, sweep, 0, bottomSideRing, BlockUV::UnfoldedFromBottom);
    addBlockSide(vertices, indices, sweep, bottomSideRing, topSideRing, BlockUV::AlongOutline);
    addBlockSide(vertices, indices, sweep, topSideRing, lastRing, BlockUV::UnfoldedFromTop);

    addBlockCap(vertices, indices, sweep.samples, sweep.halfSize, cornerRadius, sweep.rings.back(), true);
    addBlockCap(vertices, indices, sweep.samples, sweep.halfSize, cornerRadius, sweep.rings.front(), false);

    return Mesh(vertices, indices);
}

// Every band has its own vertex rings, because its u scale differs from the neighbours.
// The rim is a wall from y = 0 up to the top's outer ring, so the two always meet.
Mesh MeshFactory::concentricDisk(float radius, int bands, int ringsPerBand, int segments, float tileSize,
                                 const std::function<float(const glm::vec2&)>& height) {
    if (radius <= 0.0f || bands < 1 || ringsPerBand < 1 || segments < 3 || tileSize <= 0.0f || !height) {
        throw std::invalid_argument("MeshFactory::concentricDisk: needs radius > 0, bands >= 1, ringsPerBand >= 1, "
                                    "segments >= 3, tileSize > 0 and a height function");
    }

    const float bandWidth = radius / static_cast<float>(bands);
    const unsigned int columns = static_cast<unsigned int>(segments) + 1;  // seam column repeated, as in cylinder()
    const unsigned int rows = static_cast<unsigned int>(ringsPerBand) + 1;
    // Step of the central differences for the top normals: well under the ring spacing
    const float slopeStep = 0.1f * bandWidth / static_cast<float>(ringsPerBand);

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve((rows * static_cast<unsigned int>(bands) + 2) * columns);
    indices.reserve(6 * static_cast<size_t>(segments) * (static_cast<size_t>(ringsPerBand * bands) + 1));

    for (int band = 0; band < bands; ++band) {
        const float inner = bandWidth * static_cast<float>(band);
        const float middleCircumference = glm::two_pi<float>() * (inner + bandWidth / 2.0f);
        // Even, so a mirrored tile pair is never cut at the seam
        const float tilesAround = 2.0f * std::max(1.0f, std::round(middleCircumference / (2.0f * tileSize)));
        const unsigned int first = static_cast<unsigned int>(vertices.size());

        for (unsigned int k = 0; k < rows; ++k) {
            float ringRadius = inner + bandWidth * static_cast<float>(k) / static_cast<float>(ringsPerBand);
            for (int i = 0; i <= segments; ++i) {
                glm::vec3 direction = roundDirection(i, segments);
                glm::vec2 point = ringRadius * glm::vec2(direction.x, direction.z);
                float slopeX = (height(point + glm::vec2(slopeStep, 0.0f)) - height(point - glm::vec2(slopeStep, 0.0f))) /
                               (2.0f * slopeStep);
                float slopeZ = (height(point + glm::vec2(0.0f, slopeStep)) - height(point - glm::vec2(0.0f, slopeStep))) /
                               (2.0f * slopeStep);
                glm::vec3 normal = glm::normalize(glm::vec3(-slopeX, 1.0f, -slopeZ));
                // u decreases along i: with v pointing inward, the texture is then not mirrored from above
                float u = tilesAround * tileSize * static_cast<float>(segments - i) / static_cast<float>(segments);
                vertices.push_back({{point.x, height(point), point.y}, normal, {u, radius - ringRadius}});
            }
        }

        for (unsigned int k = 0; k + 1 < rows; ++k) {
            for (unsigned int i = 0; i < static_cast<unsigned int>(segments); ++i) {
                unsigned int inner0 = first + k * columns + i;
                unsigned int outer0 = inner0 + columns;
                unsigned int inner1 = inner0 + 1;
                unsigned int outer1 = outer0 + 1;
                indices.insert(indices.end(), {inner0, outer0, outer1});
                // At the center the inner ring is one point: this triangle would be empty
                if (band > 0 || k > 0) {
                    indices.insert(indices.end(), {inner0, outer1, inner1});
                }
            }
        }
    }

    const unsigned int rimFirst = static_cast<unsigned int>(vertices.size());
    for (int i = 0; i <= segments; ++i) {
        glm::vec3 direction = roundDirection(i, segments);
        glm::vec2 point = radius * glm::vec2(direction.x, direction.z);
        float u = radius * glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
        float top = height(point);
        vertices.push_back({radius * direction, direction, {u, 0.0f}});
        vertices.push_back({radius * direction + glm::vec3(0.0f, top, 0.0f), direction, {u, top}});
    }
    for (unsigned int i = 0; i < static_cast<unsigned int>(segments); ++i) {
        unsigned int bottom0 = rimFirst + 2 * i;
        unsigned int top0 = bottom0 + 1;
        unsigned int bottom1 = bottom0 + 2;
        unsigned int top1 = bottom0 + 3;
        indices.insert(indices.end(), {bottom0, bottom1, top1, bottom0, top1, top0});
    }

    return Mesh(vertices, indices);
}
