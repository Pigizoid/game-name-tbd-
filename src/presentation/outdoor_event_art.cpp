#include "outdoor_event_art.h"

#include "mesh_shapes.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Rogu::OutdoorEventArt {
namespace {

using Graphics::Colour;
using Graphics::Mesh;
using Graphics::Vec2;
using Graphics::Vec3;
using MeshShapes::add_box;
using MeshShapes::add_quad;
using MeshShapes::add_triangle;
using MeshShapes::shade;

constexpr Colour Soil{111, 75, 52};
constexpr Colour Grass{77, 112, 51};
constexpr Colour Wood{134, 84, 53};
constexpr double Pi = 3.141592653589793;
constexpr std::array<Vec2, 12> QuarryRim{{
    {-0.80, -0.89}, {-0.98, -0.50}, {-1.02, 0.05}, {-0.88, 0.64}, {-0.55, 0.94}, {-0.17, 1.02},
    {0.28, 1.02}, {0.67, 0.88}, {0.93, 0.54}, {1.0, 0.01}, {0.97, -0.43}, {0.83, -0.88}
}};
struct Terrace { double width, depth, height; };
constexpr std::array<Terrace, 11> QuarryTerraces{{
    {9.6, 8.0, -10.72}, {10.6, 8.6, -9.15}, {13.4, 11.1, -9.15},
    {14.2, 11.9, -7.64}, {17.8, 14.1, -7.64}, {18.8, 15.0, -6.11},
    {22.3, 17.7, -6.11}, {23.3, 18.8, -4.36}, {27.0, 21.9, -4.36},
    {28.3, 24.0, -2.05}, {37.0, 30.4, -1.95}
}};
constexpr std::size_t QuarryRoadLeft = 6;
constexpr std::size_t QuarryRoadRight = 8;

Vec3 interpolate(Vec3 a, Vec3 b, double t)
{
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
}

Vec3 quarry_corner(std::size_t level, std::size_t index)
{
    const auto& terrace = QuarryTerraces[level];
    const auto rim = QuarryRim[index];
    const double jitter = 0.31 * std::sin(index * 3.7 + level * 1.61);
    return {rim.x * terrace.width + jitter, terrace.height + 0.18 * std::cos(index * 3.1 + level * 1.7),
            32.0 + rim.y * terrace.depth + jitter};
}

std::array<Vec3, 5> quarry_road_section(std::size_t tier, double across)
{
    const auto inner = interpolate(quarry_corner(tier * 2, QuarryRoadLeft), quarry_corner(tier * 2, QuarryRoadRight), across);
    const auto outer = interpolate(quarry_corner(tier * 2 + 2, QuarryRoadLeft), quarry_corner(tier * 2 + 2, QuarryRoadRight), across);
    const double climb = tier % 2 == 0 ? across : 1.0 - across;
    const auto centre = interpolate(inner, outer, climb);
    auto near = interpolate(inner, outer, std::max(0.0, climb - 0.21));
    auto far = interpolate(inner, outer, std::min(1.0, climb + 0.21));
    near.y = far.y = centre.y;
    return {inner, near, centre, far, outer};
}

void add_grass(Mesh& mesh, Vec3 root, double size, Colour colour)
{
    for (int blade = -1; blade <= 1; ++blade) {
        const double x = root.x + blade * size * 0.17;
        const double tip = root.y + size * (blade == 0 ? 1.0 : 0.74);
        add_triangle(mesh, {{{x - size * 0.11, root.y, root.z}, {x + blade * size * 0.47, tip, root.z + size * 0.15},
                             {x + size * 0.11, root.y, root.z}}}, shade(colour, 1.0 + blade * 0.16));
    }
}

void add_path(Mesh& mesh, const std::array<Vec2, 4>& centres, double width)
{
    for (std::size_t i = 1; i < centres.size(); ++i) {
        const auto a = centres[i - 1];
        const auto b = centres[i];
        const double near_half = width * (1.0 - 0.09 * (i - 1));
        const double far_half = width * (1.0 - 0.09 * i);
        const double y = GroundHeight + 0.018;
        add_quad(mesh, {{{a.x - near_half, y, a.y}, {b.x - far_half, y, b.y},
                         {b.x + far_half, y, b.y}, {a.x + near_half, y, a.y}}}, shade(Soil, 1.4 - i * 0.10));
        mesh.triangle_colours.back() = shade(Soil, 1.30 - i * 0.075);
    }
}

void add_arrow_board(Mesh& mesh, double direction, double height, double depth)
{
    const auto point = [&](double x, double y, double z) {
        return Vec3{direction * x, height + y + x * 0.11, depth + z};
    };
    constexpr Colour board{163, 111, 71};
    constexpr std::array<Vec2, 5> outline{{{-0.22, -0.16}, {-0.22, 0.16}, {1.12, 0.16}, {1.60, 0.0}, {1.12, -0.16}}};
    for (std::size_t i = 0; i < outline.size(); ++i) {
        const auto a = outline[i];
        const auto b = outline[(i + 1) % outline.size()];
        auto front_a = point(a.x, a.y, -0.07);
        auto front_b = point(b.x, b.y, -0.07);
        auto back_a = point(a.x, a.y, 0.05);
        auto back_b = point(b.x, b.y, 0.05);
        if (direction < 0.0) {
            std::swap(front_a, front_b);
            std::swap(back_a, back_b);
        }
        add_triangle(mesh, {point(0.45, 0.0, -0.07), front_a, front_b}, shade(board, i % 2 ? 1.0 : 1.08));
        add_triangle(mesh, {point(0.45, 0.0, 0.05), back_b, back_a}, shade(board, 0.74));
        add_quad(mesh, {front_b, front_a, back_a, back_b}, shade(board, 0.67));
    }
}

} // namespace

Mesh make_night_woodline()
{
    Mesh mesh;
    for (int i = -11; i <= 11; ++i) {
        const double x = i * 1.95 + 0.49 * std::sin(i * 2.0);
        const double z = 26.0 + 6.8 * std::abs(std::sin(i * 1.6));
        const double height = 1.85 + 1.53 * std::abs(std::cos(i * 2.27));
        const double width = height * (0.26 + 0.07 * std::abs(std::sin(i * 4.67)));
        const auto colour = shade({32, 38, 40}, 0.87 + 0.17 * std::cos(i * 2.57));
        add_box(mesh, {x - 0.075, GroundHeight, z}, {x + 0.075, GroundHeight + height * 0.55, z + 0.14},
                {36, 34, 35});
        for (double tier : {0.18, 0.38, 0.59}) {
            const double y = GroundHeight + height * tier;
            const double half = width * (1.11 - tier);
            const Vec3 tip{x + 0.15, y + height * 0.49, z + 0.32};
            const Vec3 fold{x, y, z - 0.23};
            add_triangle(mesh, {{{x - half, y, z + 0.16}, tip, fold}}, colour);
            add_triangle(mesh, {{fold, tip, {x + half, y, z + 0.08}}}, shade(colour, 0.80));
        }
    }
    return mesh;
}

Mesh make_burrow()
{
    Mesh mesh;
    constexpr int Segments = 18;
    constexpr std::array<double, 5> radii{2.0, 1.16, 1.0, 0.81, 0.51};
    constexpr std::array<double, 5> depth{0.18, 0.0, 0.09, 0.75, 2.45};
    constexpr std::array<Colour, 4> colours{Grass, {78, 101, 46}, Soil, {48, 32, 25}};
    const auto vertex = [&](std::size_t ring, int segment) {
        const double angle = 2.0 * Pi * (segment % Segments) / Segments;
        const double radius = radii[ring] * (1.0 + 0.060 * std::sin(5.0 * angle) + 0.032 * std::cos(9.0 * angle));
        const double horizontal = std::cos(angle) * radius;
        const double vertical = std::sin(angle) * radius;
        return Vec3{-0.22 + horizontal * 3.25, -0.34 + vertical * 1.77,
                    8.02 + vertical * 1.65 + depth[ring]};
    };
    for (int segment = 0; segment < Segments; ++segment) {
        for (std::size_t ring = 0; ring < colours.size(); ++ring) {
            const double tone = 0.88 + (segment * 7 % 9) * 0.038;
            add_quad(mesh, {vertex(ring, segment), vertex(ring + 1, segment),
                            vertex(ring + 1, segment + 1), vertex(ring, segment + 1)}, shade(colours[ring], tone));
            mesh.triangle_colours.back() = shade(colours[ring], tone * 0.88);
        }
        add_triangle(mesh, {vertex(4, segment + 1), vertex(4, segment), {-0.20, -0.34, 10.9}}, {17, 14, 13});
        if (segment % 3 != 1) {
            add_grass(mesh, vertex(1, segment), 0.24 + (segment % 4) * 0.041, {103, 128, 57});
        }
    }
    return mesh;
}

Mesh make_dust_particle()
{
    Mesh mesh;
    constexpr std::array<Vec3, 4> rim{{{-0.5, 0, 0}, {0, 0, -0.5}, {0.5, 0, 0}, {0, 0, 0.5}}};
    for (std::size_t i = 0; i < rim.size(); ++i) {
        const auto next = (i + 1) % rim.size();
        add_triangle(mesh, {{{0, 0.5, 0}, rim[i], rim[next]}}, {139, 143, 138});
        add_triangle(mesh, {{{0, -0.5, 0}, rim[next], rim[i]}}, {94, 100, 97});
    }
    return mesh;
}

Mesh make_den_cliff()
{
    Mesh mesh;
    // The first strip lines the opening, leaving room for pets to cross the cave mouth.
    constexpr std::array<Vec2, 10> opening{{
        {1.98, 0}, {2.10, 1.02}, {1.85, 2.16}, {1.27, 3.05}, {0.40, 3.44},
        {-0.54, 3.34}, {-1.54, 2.98}, {-2.03, 2.30}, {-2.24, 1.26}, {-2.07, 0}
    }};
    constexpr std::array<Vec2, 10> crest{{
        {7.9, 0}, {7.55, 1.6}, {7.0, 3.38}, {5.4, 4.37}, {2.6, 5.51},
        {-0.9, 5.06}, {-3.5, 4.64}, {-6.1, 4.0}, {-7.2, 2.34}, {-8.15, 0}
    }};
    const auto stone_point = [&](Vec2 point, double z) {
        return Vec3{DenMouth.x + point.x, GroundHeight + point.y, z};
    };
    const auto lip = [&](std::size_t i) {
        return stone_point({opening[i].x * 1.31, opening[i].y * 1.17}, DenMouth.z - 0.34 - 0.09 * (i % 4));
    };
    for (std::size_t i = 1; i < opening.size(); ++i) {
        const auto a = opening[i - 1];
        const auto b = opening[i];
        const auto tone = 0.80 + (i * 5 % 8) * 0.068;
        add_quad(mesh, {lip(i - 1), lip(i), stone_point(crest[i], DenMouth.z + 1.3),
                        stone_point(crest[i - 1], DenMouth.z + 1.3)}, shade({104, 99, 87}, tone));
        mesh.triangle_colours.back() = shade({104, 99, 87}, tone * 0.87);
        add_quad(mesh, {stone_point(a, DenMouth.z), stone_point(b, DenMouth.z), lip(i), lip(i - 1)},
                 shade({107, 98, 80}, tone * 0.82));
        add_quad(mesh, {stone_point(a, DenMouth.z), stone_point(b, DenMouth.z),
                        stone_point({b.x * 0.83, b.y * 0.92}, DenMouth.z + 3.25),
                        stone_point({a.x * 0.83, a.y * 0.92}, DenMouth.z + 3.25)}, shade({40, 35, 29}, tone));
    }
    constexpr double cave_floor = GroundHeight + 0.070;
    add_quad(mesh, {{{DenMouth.x - 2.08, cave_floor, DenMouth.z},
                     {DenMouth.x - 2.08, cave_floor, DenMouth.z + 3.40},
                     {DenMouth.x + 2.04, cave_floor, DenMouth.z + 3.40},
                     {DenMouth.x + 2.04, cave_floor, DenMouth.z}}}, {58, 46, 37});
    // Extend the back wall beyond the mouth's sight lines so the sky cannot show through the rim.
    add_box(mesh, {DenMouth.x - 3.55, GroundHeight, DenMouth.z + 3.28},
            {DenMouth.x + 3.51, GroundHeight + 4.37, DenMouth.z + 3.48}, {22, 20, 18});
    for (int i = 0; i < 28; ++i) {
        const double side = i % 2 ? -1.0 : 1.0;
        const double x = DenMouth.x + side * (1.94 + 0.22 * (i * 3 % 15));
        const double z = 5.8 + (i * 7 % 27) * 0.19;
        add_grass(mesh, {x, GroundHeight + 0.063, z}, 0.15 + (i % 4) * 0.051, shade(Grass, 0.66));
    }
    return mesh;
}

Mesh make_trail_ground()
{
    Mesh mesh;
    for (int row = 0; row < 18; ++row) {
        const double z = 3.5 + row * 2.6;
        for (int column = -16; column < 16; ++column) {
            const double x = column * 2.6;
            const double light = 0.85 + 0.22 * (0.5 + 0.5 * std::sin(column * 1.71 + row * 2.47));
            add_quad(mesh, {{{x, GroundHeight, z}, {x, GroundHeight, z + 2.6},
                             {x + 2.6, GroundHeight, z + 2.6}, {x + 2.6, GroundHeight, z}}}, shade(Grass, light));
            mesh.triangle_colours.back() = shade(Grass, light * 1.06);
        }
    }
    add_path(mesh, {{{0, 3.5}, {0.04, 6.4}, {0.04, 9.1}, {0, 12.2}}}, 1.34);
    add_path(mesh, {{{0.02, 12.06}, {-2.35, 17.3}, {-6.65, 25.5}, {-13.8, 48.0}}}, 1.12);
    add_path(mesh, {{{0.02, 12.06}, {2.42, 17.1}, {7.75, 27.1}, {15.7, 48.0}}}, 1.12);
    for (int i = 0; i < 30; ++i) {
        const double side = i % 2 ? -1 : 1;
        const double z = 5.4 + (i * 7 % 31) * 0.48;
        const double x = side * (1.7 + (i * 13 % 11) * 0.28 + std::max(0.0, z - 12.2) * 0.57);
        add_grass(mesh, {x, GroundHeight, z}, 0.16 + (i % 5) * 0.053, shade(Grass, 1.4));
    }
    return mesh;
}

Mesh make_trail_sign()
{
    Mesh mesh;
    add_box(mesh, {-0.115, -0.09, -0.10}, {0.115, 3.30, 0.10}, Wood);
    add_box(mesh, {-0.145, 3.22, -0.13}, {0.145, 3.38, 0.13}, shade(Wood, 1.14));
    add_arrow_board(mesh, -1.0, 3.04, -0.12);
    add_arrow_board(mesh, 1.0, 2.64, -0.13);
    for (double y : {2.64, 3.04}) {
        add_box(mesh, {-0.033, y - 0.033, -0.215}, {0.033, y + 0.033, -0.185}, {85, 79, 69});
    }
    return mesh;
}

const QuarryRoute& quarry_route()
{
    static const auto route = [] {
        QuarryRoute points{};
        for (std::size_t i = 0; i + 1 < points.size(); ++i) {
            const auto tier = i / QuarryRoadSegmentsPerTier;
            const double progress = static_cast<double>(i % QuarryRoadSegmentsPerTier) / QuarryRoadSegmentsPerTier;
            points[i] = quarry_road_section(tier, tier % 2 == 0 ? progress : 1.0 - progress)[2];
        }
        points.back() = quarry_road_section(4, 1.0)[2];
        return points;
    }();
    return route;
}

Mesh make_quarry()
{
    Mesh mesh;
    // The lower rock bed closes gaps between the visible benches at the near edge.
    add_quad(mesh, {{{-37.0, -11.0, 5.0}, {-37.0, -11.0, 48.0},
                     {37.0, -11.0, 48.0}, {37.0, -11.0, 5.0}}}, {81, 70, 61});
    for (std::size_t level = 1; level < QuarryTerraces.size(); ++level) {
        const bool bench = level % 2 == 0;
        const Colour rock = bench ? Colour{131, 116, 97} : Colour{104, 89, 78};
        for (std::size_t i = 1; i < QuarryRim.size(); ++i) {
            if (i > QuarryRoadLeft && i <= QuarryRoadRight) {
                continue;
            }
            const double tone = 0.77 + (i * 3 % 7) * 0.047 + level * 0.024;
            add_quad(mesh, {quarry_corner(level - 1, i - 1), quarry_corner(level, i - 1),
                            quarry_corner(level, i), quarry_corner(level - 1, i)},
                     shade(rock, tone));
            mesh.triangle_colours.back() = shade(rock, tone * 0.88);
        }
    }
    // Leave the near side open so the bottom and the ramps are visible from the rim.
    constexpr Vec3 basin{0.0, -10.74, 30.0};
    for (std::size_t i = 0; i < QuarryRim.size(); ++i) {
        add_triangle(mesh, {basin, quarry_corner(0, i), quarry_corner(0, (i + 1) % QuarryRim.size())},
                     shade({96, 83, 73}, 0.85 + (i * 5 % 7) * 0.042));
    }

    // Cut each switchback into the rock between two terraces on the right wall.
    constexpr std::array<Colour, 4> road_colours{{{116, 100, 86}, {180, 157, 127}, {180, 157, 127}, {107, 93, 81}}};
    for (std::size_t tier = 0; tier * 2 + 2 < QuarryTerraces.size(); ++tier) {
        auto near = quarry_road_section(tier, 0.0);
        for (std::size_t step = 1; step <= QuarryRoadSegmentsPerTier; ++step) {
            const auto far = quarry_road_section(tier, static_cast<double>(step) / QuarryRoadSegmentsPerTier);
            for (std::size_t strip = 0; strip < road_colours.size(); ++strip) {
                const double tone = 0.90 + (tier * 3 + step * 5) % 7 * 0.023;
                add_quad(mesh, {near[strip], near[strip + 1], far[strip + 1], far[strip]}, shade(road_colours[strip], tone));
            }
            near = far;
        }
        // The side faces join the cut to the adjacent, uncut terrace sections.
        for (const auto side : {QuarryRoadLeft, QuarryRoadRight}) {
            const auto edge = quarry_road_section(tier, side == QuarryRoadLeft ? 0.0 : 1.0);
            const auto crest = quarry_corner(tier * 2 + 1, side);
            for (std::size_t strip = 1; strip < edge.size(); ++strip) {
                if (side == QuarryRoadLeft) {
                    add_triangle(mesh, {crest, edge[strip], edge[strip - 1]}, {107, 91, 79});
                } else {
                    add_triangle(mesh, {crest, edge[strip - 1], edge[strip]}, {107, 91, 79});
                }
            }
        }
    }
    // Frame the view from the near rim while leaving the main switchback exposed.
    constexpr std::array<Vec3, 9> ledge{{
        {-11.0, -3.12, 8.4}, {-6.6, -3.15, 8.65}, {-4.3, -3.30, 8.02},
        {-2.3, -3.42, 7.62}, {-0.1, -3.48, 7.48}, {2.2, -3.37, 7.82},
        {4.6, -3.24, 8.40}, {7.2, -3.10, 8.60}, {11.0, -3.12, 8.9}
    }};
    for (std::size_t i = 1; i < ledge.size(); ++i) {
        const auto& a = ledge[i - 1];
        const auto& b = ledge[i];
        const double tone = 0.86 + (i * 3 % 7) * 0.035;
        add_quad(mesh, {{{a.x, a.y - 0.25, 2.6}, a, b, {b.x, b.y - 0.25, 2.6}}},
                 shade({111, 95, 78}, tone));
        mesh.triangle_colours.back() = shade({111, 95, 78}, tone * 0.86);
    }
    return mesh;
}

} // namespace Rogu::OutdoorEventArt
