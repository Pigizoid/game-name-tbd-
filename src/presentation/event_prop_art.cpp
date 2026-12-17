#include "event_prop_art.h"

#include "mesh_shapes.h"

#include <cmath>

namespace Rogu::EventPropArt {
namespace {

using Graphics::Colour;
using Graphics::Mesh;
using Graphics::Vec3;
using MeshShapes::add_box;
using MeshShapes::add_quad;
using MeshShapes::add_triangle;
using MeshShapes::shade;

constexpr double Turn = 6.283185307179586;

Vec3 polar(double radius, double height, double angle)
{
    return {radius * std::cos(angle), height, radius * std::sin(angle)};
}

void add_ring_strip(Mesh& mesh, int sides, double low_radius, double low_y, double high_radius, double high_y,
                    Colour colour)
{
    for (int i = 0; i < sides; ++i) {
        const double a = Turn * i / sides;
        const double b = Turn * (i + 1) / sides;
        add_quad(mesh, {polar(low_radius, low_y, a), polar(high_radius, high_y, a),
                        polar(high_radius, high_y, b), polar(low_radius, low_y, b)},
                 shade(colour, 0.82 + (i * 3 % 7) * 0.031));
    }
}

void add_log(Mesh& mesh, double yaw, double height, double length)
{
    constexpr int Sides = 7;
    constexpr Colour Bark{102, 61, 36};
    const auto point = [yaw, height](double along, double angle, double radius) {
        const double side = std::cos(angle) * radius;
        return Vec3{along * std::sin(yaw) + side * std::cos(yaw), height + std::sin(angle) * radius,
                    along * std::cos(yaw) - side * std::sin(yaw)};
    };
    for (int i = 0; i < Sides; ++i) {
        const double a = Turn * i / Sides;
        const double b = Turn * (i + 1) / Sides;
        const auto near_a = point(-length, a, 0.15);
        const auto near_b = point(-length, b, 0.15);
        const auto far_a = point(length, a, 0.13);
        const auto far_b = point(length, b, 0.13);
        add_quad(mesh, {near_a, near_b, far_b, far_a}, shade(Bark, 0.72 + i * 0.066));
        add_triangle(mesh, {point(-length, 0.0, 0.0), near_b, near_a}, {133, 89, 51});
        add_triangle(mesh, {point(length, 0.0, 0.0), far_a, far_b}, {100, 68, 44});
    }
}

} // namespace

Mesh make_campfire_base()
{
    Mesh mesh;
    constexpr int Sides = 13;
    // Rings provide the pool of warm light without requiring a scene light in the renderer.
    constexpr std::array<double, 4> radius{3.4, 2.52, 1.65, 0.92};
    constexpr std::array<Colour, 3> ground{{{49, 36, 29}, {70, 48, 34}, {99, 64, 40}}};
    for (std::size_t ring = 0; ring < ground.size(); ++ring) {
        for (int i = 0; i < Sides; ++i) {
            const double a = Turn * i / Sides;
            const double b = Turn * (i + 1) / Sides;
            const double y = 0.064 + ring * 0.002;
            add_quad(mesh, {polar(radius[ring], y, a), polar(radius[ring + 1], y, a),
                            polar(radius[ring + 1], y, b), polar(radius[ring], y, b)},
                     shade(ground[ring], 0.91 + (i * 3 % 5) * 0.038));
        }
    }
    for (int i = 0; i < 9; ++i) {
        const double angle = Turn * i / 9.0;
        const auto centre = polar(1.04 + i % 2 * 0.07, 0.0, angle);
        const double rock = 0.13 + (i * 5 % 4) * 0.018;
        const auto colour = shade({103, 98, 88}, 0.75 + (i * 3 % 8) * 0.054);
        add_box(mesh, {centre.x - rock, 0.04, centre.z - rock},
                {centre.x + rock, 0.19 + rock * 0.3, centre.z + rock}, colour);
    }
    add_log(mesh, 0.58, 0.23, 0.80);
    add_log(mesh, -0.99, 0.29, 0.82);
    add_log(mesh, 1.80, 0.40, 0.59);
    return mesh;
}

Mesh make_flame(Colour base, Colour tip)
{
    Mesh mesh;
    constexpr int Sides = 6;
    add_ring_strip(mesh, Sides, 0.24, 0.0, 0.38, 0.24, base);
    add_ring_strip(mesh, Sides, 0.38, 0.24, 0.23, 0.61, base);
    for (int i = 0; i < Sides; ++i) {
        const double a = Turn * i / Sides;
        const double b = Turn * (i + 1) / Sides;
        add_triangle(mesh, {polar(0.23, 0.61, a), {0.18, 1.27, 0.04}, polar(0.23, 0.61, b)},
                     shade(tip, 0.83 + i * 0.030));
    }
    return mesh;
}

Mesh make_trinket_pedestal()
{
    Mesh mesh;
    constexpr Colour Bronze{166, 118, 63};
    constexpr Colour GreenStone{66, 89, 81};
    add_ring_strip(mesh, 8, 0.42, 0.0, 0.42, 0.05, shade(Bronze, 0.71));
    add_ring_strip(mesh, 8, 0.42, 0.05, 0.33, 0.11, Bronze);
    add_ring_strip(mesh, 8, 0.33, 0.11, 0.22, 0.17, GreenStone);
    add_ring_strip(mesh, 8, 0.22, 0.17, 0.25, 0.34, GreenStone);
    add_ring_strip(mesh, 8, 0.25, 0.34, 0.38, 0.38, Bronze);
    add_ring_strip(mesh, 8, 0.38, 0.38, 0.42, PedestalHeight - 0.03, shade(Bronze, 1.19));
    add_ring_strip(mesh, 8, 0.42, PedestalHeight - 0.03, 0.36, PedestalHeight, Bronze);
    for (int i = 0; i < 8; ++i) {
        const double a = Turn * i / 8.0;
        const double b = Turn * (i + 1) / 8.0;
        add_triangle(mesh, {{polar(0.36, PedestalHeight, b), polar(0.36, PedestalHeight, a),
                             {0, PedestalHeight, 0}}}, {78, 100, 91});
        const auto foot = polar(0.31, 0.0, a);
        add_box(mesh, {foot.x - 0.032, 0.087, foot.z - 0.032}, {foot.x + 0.032, 0.145, foot.z + 0.032},
                shade(Bronze, 1.24));
    }
    return mesh;
}

Mesh make_filing_cabinet(Colour colour)
{
    Mesh mesh;
    constexpr double top = FilingDrawerBottom + FilingDrawerStep * FilingDrawerCount + 0.17;
    add_box(mesh, {-0.75, 0.0, -0.52}, {0.75, 0.19, 0.56}, shade(colour, 0.72));
    add_box(mesh, {-0.75, 0.17, -0.51}, {-0.63, top, 0.57}, colour);
    add_box(mesh, {0.63, 0.17, -0.51}, {0.75, top, 0.57}, colour);
    add_box(mesh, {-0.65, 0.17, 0.44}, {0.65, top, 0.57}, shade(colour, 0.55));
    for (int shelf = 0; shelf <= FilingDrawerCount; ++shelf) {
        const double y = FilingDrawerBottom + shelf * FilingDrawerStep;
        add_box(mesh, {-0.65, y - 0.038, -0.51}, {0.65, y + 0.022, 0.51}, shade(colour, 0.64));
    }
    add_box(mesh, {-0.78, top - 0.15, -0.56}, {0.78, top, 0.60}, shade(colour, 1.09));
    return mesh;
}

Mesh make_filing_drawer(Colour colour)
{
    Mesh mesh;
    add_box(mesh, {-0.60, 0.040, -0.49}, {0.60, 0.782, -0.38}, colour);
    add_box(mesh, {-0.56, 0.054, -0.38}, {0.56, 0.14, 0.39}, shade(colour, 0.74));
    add_box(mesh, {-0.56, 0.14, -0.39}, {-0.48, 0.61, 0.39}, shade(colour, 0.85));
    add_box(mesh, {0.48, 0.14, -0.39}, {0.56, 0.61, 0.39}, shade(colour, 0.85));
    add_box(mesh, {-0.56, 0.14, 0.32}, {0.56, 0.61, 0.39}, shade(colour, 0.77));
    add_box(mesh, {-0.37, 0.13, -0.27}, {0.38, 0.26, 0.28}, {141, 124, 91});
    add_box(mesh, {-0.29, 0.25, -0.14}, {0.40, 0.30, 0.31}, {168, 153, 120});
    add_box(mesh, {-0.20, 0.46, -0.512}, {0.20, 0.65, -0.481}, {72, 73, 74});
    add_box(mesh, {-0.16, 0.494, -0.518}, {0.16, 0.616, -0.51}, {181, 171, 140});
    for (double x : {-0.19, 0.15}) {
        add_box(mesh, {x, 0.262, -0.60}, {x + 0.04, 0.376, -0.48}, {166, 168, 160});
    }
    add_box(mesh, {-0.19, 0.26, -0.615}, {0.19, 0.311, -0.572}, {185, 184, 169});
    return mesh;
}

} // namespace Rogu::EventPropArt
