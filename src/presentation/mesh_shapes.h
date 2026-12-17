#pragma once

#include "../../rogu_graphics.h"

#include <algorithm>

namespace Rogu::MeshShapes {

inline Graphics::Colour shade(Graphics::Colour colour, double factor)
{
    const auto channel = [factor](int value) {
        return static_cast<int>(std::clamp(value * factor, 0.0, 255.0));
    };
    return {channel(colour.r), channel(colour.g), channel(colour.b), colour.a};
}

inline void add_quad(Graphics::Mesh& mesh, const std::array<Graphics::Vec3, 4>& vertices,
                     Graphics::Colour colour)
{
    const int first = static_cast<int>(mesh.vertices.size());
    mesh.vertices.insert(mesh.vertices.end(), vertices.begin(), vertices.end());
    mesh.triangles.push_back({first, first + 1, first + 2});
    mesh.triangles.push_back({first, first + 2, first + 3});
    mesh.triangle_colours.insert(mesh.triangle_colours.end(), 2, colour);
}

inline void add_triangle(Graphics::Mesh& mesh, const std::array<Graphics::Vec3, 3>& vertices,
                         Graphics::Colour colour)
{
    const int first = static_cast<int>(mesh.vertices.size());
    mesh.vertices.insert(mesh.vertices.end(), vertices.begin(), vertices.end());
    mesh.triangles.push_back({first, first + 1, first + 2});
    mesh.triangle_colours.push_back(colour);
}

inline void add_box(Graphics::Mesh& mesh, Graphics::Vec3 low, Graphics::Vec3 high,
                    Graphics::Colour colour)
{
    using Graphics::Vec3;
    const Vec3 a{low.x, low.y, low.z}, b{low.x, high.y, low.z};
    const Vec3 c{high.x, high.y, low.z}, d{high.x, low.y, low.z};
    const Vec3 e{low.x, low.y, high.z}, f{low.x, high.y, high.z};
    const Vec3 g{high.x, high.y, high.z}, h{high.x, low.y, high.z};
    add_quad(mesh, {a, b, c, d}, colour);
    add_quad(mesh, {h, g, f, e}, shade(colour, 0.80));
    add_quad(mesh, {e, f, b, a}, shade(colour, 0.72));
    add_quad(mesh, {d, c, g, h}, shade(colour, 0.84));
    add_quad(mesh, {b, f, g, c}, shade(colour, 1.18));
    add_quad(mesh, {e, a, d, h}, shade(colour, 0.64));
}

} // namespace Rogu::MeshShapes
