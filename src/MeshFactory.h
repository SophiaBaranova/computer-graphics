#pragma once

#include "Mesh.h"

#include <glm/glm.hpp>

#include <functional>
#include <vector>

class MeshFactory {
public:
    // Unit cube centered at the origin (from -0.5 to 0.5 on each axis)
    static Mesh box();

    // Unit square in the XZ plane centered at the origin, normal +Y, UV 0..1
    static Mesh plane();

    // Round primitives of unit size centered at the origin, axis +Y. Angle φ = 0 points to -Z,
    // so the UV seam (u = 0 / u = 1, a duplicated vertex column) is at the back.
    // Cylinder: radius 0.5, y from -0.5 to 0.5, smooth side, flat caps.
    // Sphere: radius 0.5, segments / 4 rings per half (rounded up); each half's texture is unrolled
    // from its pole, with a UV seam at the equator (UVs in the mesh's units).
    static Mesh cylinder(int segments);
    static Mesh sphere(int segments);

    // Surface of revolution: the profile of (r, y) points (r >= 0, metres) rotated about +Y.
    // The profile runs counter-clockwise around the section (r to the right, y up): from the bottom of
    // the axis outward, up and back to the axis, so the normals point outward. A point on the axis closes
    // the shape there. A turn sharper than 30° at a profile point is a sharp edge, a smaller one is smooth.
    // Built at real size, UVs in metres: one coordinate is the distance along the profile, the other
    // the distance around, measured at the profile's largest radius for every row. So each column has one
    // "around" value, and the texture lines run straight along the meridians and the rings (narrower rows
    // get the texture squeezed around instead of sheared). uAxis picks where the texture u (the grain
    // of a wood texture) runs: up the profile or around it. The UV seam is at -Z, as in cylinder().
    enum class LatheUAxis { AlongProfile, Around };
    static Mesh lathe(const std::vector<glm::vec2>& profile, int segments, LatheUAxis uAxis);

    // Arched niche in a wall, built at real size, UVs in metres. The wall face is the plane z = 0 facing +Z,
    // the origin is the bottom middle of the opening, the recess goes back to z = -depth. The opening is
    // width wide, straight up to height - width / 2, then a half circle up to height (height > width / 2).
    // segments = steps per 90° of the arc.
    // arch: the inner surfaces (jambs and vault as one strip, the floor, the back) facing into the niche.
    // archFace: the wall face around the arch top, inside the width x height rectangle; segments must be
    // even, so the rectangle's top corners are hit exactly. Separate meshes, so the niche can be shaded
    // apart from the wall.
    static Mesh arch(float width, float height, float depth, int segments);
    static Mesh archFace(float width, float height, int segments);

    // Rounded shapes are built at their real size (scaling would stretch the rounding),
    // and their UVs are in metres: the material sets uvScale = 1 / tile size.
    // segments = steps per 90° of rounding.

    // A slab with every edge rounded: the core outline in the XY plane (counter-clockwise) grown by radius
    // on every side, extruded along Z to the full depth (centered on z = 0). The core must be star-shaped
    // from the average of its points (the flat faces are a fan around it). Radius 0 gives sharp edges
    // (the rounding rows coincide, so segments = 1 is enough).
    // UV seams: across the first core point and where the edge roundings meet the straight part
    // of the side. Keep the core convex where radius > 0 (see SlabUV in MeshFactory.cpp).
    static Mesh roundedSlab(const std::vector<glm::vec2>& core, float depth, float radius, int segments);

    // Box of the given size centered at the origin with all edges and corners rounded; the seam is under it
    static Mesh roundedBox(const glm::vec3& size, float radius, int segments);

    // Box of the given size centered at the origin with vertical edges of cornerRadius and
    // top and bottom edges of their own radii (0 = sharp; each at most cornerRadius).
    // UV seams: at the back middle (-Z) of the straight side and where the edge roundings meet it.
    static Mesh roundedBlock(const glm::vec3& size, float cornerRadius, float topRadius, float bottomRadius,
                             int segments);

    // Disk of concentric equal bands with a rim, standing on y = 0. The top is at height(x, z), its normals
    // follow the slope; the rim is a wall from y = 0 up to the top edge. The texture follows the circles:
    // u runs around, v runs inward from the edge (UVs in metres). Each band fits an even number
    // of tileSize around, so there is no radial seam even with a mirrored-repeat texture,
    // only circular ones between the bands. ringsPerBand subdivides the bands for a curved top.
    static Mesh concentricDisk(float radius, int bands, int ringsPerBand, int segments, float tileSize,
                               const std::function<float(const glm::vec2&)>& height);
};
