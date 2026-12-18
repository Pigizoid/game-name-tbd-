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

void add_beam(Mesh& mesh, Vec3 a, Vec3 b, double half_width, Colour colour)
{
    const Vec3 direction{b.x - a.x, b.y - a.y, b.z - a.z};
    const double length = std::hypot(direction.x, direction.y, direction.z);
    const double plane = std::hypot(direction.x, direction.z);
    const Vec3 side = plane > 0.0
        ? Vec3{direction.z / plane, 0.0, -direction.x / plane}
        : Vec3{1.0, 0.0, 0.0};
    const Vec3 up{(direction.y * side.z - direction.z * side.y) / length,
                  (direction.z * side.x - direction.x * side.z) / length,
                  (direction.x * side.y - direction.y * side.x) / length};
    const auto corners = [&](Vec3 end) {
        const auto point = [&](double u, double v) {
            return Vec3{end.x + half_width * (u * side.x + v * up.x),
                        end.y + half_width * (u * side.y + v * up.y),
                        end.z + half_width * (u * side.z + v * up.z)};
        };
        return std::array<Vec3, 4>{point(-1, -1), point(1, -1), point(1, 1), point(-1, 1)};
    };
    const auto start = corners(a);
    const auto end = corners(b);
    add_quad(mesh, {start[3], start[2], start[1], start[0]}, shade(colour, 0.75));
    add_quad(mesh, end, shade(colour, 1.12));
    for (std::size_t i = 0; i < start.size(); ++i) {
        const auto next = (i + 1) % start.size();
        add_quad(mesh, {start[i], start[next], end[next], end[i]}, shade(colour, 0.73 + i * 0.12));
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

Mesh make_camp_tent(Colour canvas)
{
    Mesh mesh;
    constexpr Vec3 left{-1.21, 0.04, -1.05}, right{1.22, 0.04, -1.05};
    constexpr Vec3 ridge{0.06, 1.65, -1.05}, rear_ridge{-0.09, 1.52, 1.38};
    constexpr Vec3 rear_left{-1.13, 0.04, 1.37}, rear_right{1.14, 0.04, 1.37};
    const Vec3 left_fold{-0.86, 0.68, 0.24}, right_fold{0.85, 0.61, 0.17};
    add_triangle(mesh, {left, left_fold, ridge}, shade(canvas, 0.82));
    add_triangle(mesh, {left_fold, rear_ridge, ridge}, shade(canvas, 0.74));
    add_triangle(mesh, {left_fold, rear_left, rear_ridge}, shade(canvas, 0.66));
    add_triangle(mesh, {left, rear_left, left_fold}, shade(canvas, 0.71));
    add_triangle(mesh, {ridge, right_fold, right}, canvas);
    add_triangle(mesh, {ridge, rear_ridge, right_fold}, shade(canvas, 0.92));
    add_triangle(mesh, {right_fold, rear_right, right}, shade(canvas, 0.82));
    add_triangle(mesh, {rear_ridge, rear_right, right_fold}, shade(canvas, 0.84));
    add_triangle(mesh, {rear_left, rear_right, rear_ridge}, shade(canvas, 0.57));
    const Vec3 door_left{-0.44, 0.05, -1.08}, door_right{0.55, 0.05, -1.08};
    const Vec3 door_top{0.07, 1.29, -1.07};
    add_triangle(mesh, {door_left, door_top, door_right}, {29, 25, 26});
    add_quad(mesh, {left, ridge, door_top, door_left}, shade(canvas, 1.06));
    add_quad(mesh, {door_top, ridge, right, door_right}, shade(canvas, 0.90));
    add_beam(mesh, door_left, door_top, 0.014, shade(canvas, 1.24));
    add_beam(mesh, door_right, door_top, 0.014, shade(canvas, 1.17));
    for (double side : {-1.0, 1.0}) {
        const Vec3 stake{side * 1.48, -0.01, -1.69};
        add_beam(mesh, ridge, stake, 0.012, {138, 113, 81});
        add_beam(mesh, {stake.x, -0.13, stake.z + 0.05}, {stake.x, 0.13, stake.z}, 0.027, {96, 71, 49});
    }
    return mesh;
}

Mesh make_watch_tower()
{
    Mesh mesh;
    constexpr Colour beam{104, 77, 62}, plank{129, 96, 73}, roof{75, 77, 84};
    constexpr double deck = 4.12;
    constexpr std::array<Vec3, 4> feet{{{-1.56, -0.14, -1.48}, {1.56, -0.14, -1.48},
                                       {1.56, -0.14, 1.48}, {-1.56, -0.14, 1.48}}};
    constexpr std::array<Vec3, 4> posts{{{-0.90, deck, -0.88}, {0.90, deck, -0.88},
                                        {0.90, deck, 0.88}, {-0.90, deck, 0.88}}};
    const auto at_height = [&](std::size_t i, double fraction) {
        const auto& foot = feet[i];
        const auto& post = posts[i];
        return Vec3{foot.x + (post.x - foot.x) * fraction,
                    foot.y + (post.y - foot.y) * fraction,
                    foot.z + (post.z - foot.z) * fraction};
    };
    for (std::size_t i = 0; i < feet.size(); ++i) {
        const auto next = (i + 1) % feet.size();
        add_beam(mesh, feet[i], posts[i], 0.11, beam);
        add_beam(mesh, at_height(i, 0.13), at_height(next, 0.91), 0.061, shade(beam, 0.87));
        add_beam(mesh, at_height(next, 0.13), at_height(i, 0.91), 0.067, beam);
        add_beam(mesh, at_height(i, 0.51), at_height(next, 0.51), 0.073, shade(beam, 1.09));
    }
    for (double x : {-0.43, 0.23}) {
        add_beam(mesh, {x, 0.0, -1.91}, {x, deck + 0.62, -1.10}, 0.047, shade(plank, 0.86));
    }
    for (int rung = 1; rung <= 11; ++rung) {
        const double y = 0.35 * rung;
        const double z = -1.91 + y * 0.81 / (deck + 0.62);
        add_box(mesh, {-0.47, y, z - 0.052}, {0.27, y + 0.07, z + 0.054}, plank);
    }
    add_box(mesh, {-1.40, deck - 0.24, -1.33}, {1.40, deck, 1.33}, plank);
    for (double x : {-1.25, 1.15}) {
        for (double z : {-1.18, 1.08}) {
            add_box(mesh, {x, deck, z}, {x + 0.10, deck + 1.49, z + 0.10}, plank);
        }
    }
    add_box(mesh, {-1.25, deck, 0.60}, {1.25, deck + 0.54, 1.15}, shade(plank, 0.77));
    add_box(mesh, {-1.05, deck + 0.57, 0.58}, {1.02, deck + 1.46, 0.68}, {92, 76, 70});
    for (double y : {deck + 0.34, deck + 0.69}) {
        add_box(mesh, {-1.31, y, -1.20}, {-1.23, y + 0.07, 1.20}, plank);
        add_box(mesh, {1.23, y, -1.20}, {1.31, y + 0.07, 1.20}, plank);
        add_box(mesh, {-1.31, y, -1.20}, {-0.54, y + 0.07, -1.12}, plank);
        add_box(mesh, {0.35, y, -1.20}, {1.31, y + 0.07, -1.12}, plank);
    }
    constexpr std::array<Vec3, 4> eaves{{{-1.56, deck + 1.50, -1.53}, {1.56, deck + 1.50, -1.53},
                                        {1.56, deck + 1.50, 1.53}, {-1.56, deck + 1.50, 1.53}}};
    constexpr Vec3 peak{0.03, deck + 2.33, 0.07};
    for (std::size_t i = 0; i < eaves.size(); ++i) {
        const auto next = (i + 1) % eaves.size();
        add_triangle(mesh, {eaves[i], peak, eaves[next]}, shade(roof, 1.20 - i * 0.12));
        add_beam(mesh, eaves[i], eaves[next], 0.06, shade(plank, 0.80));
    }
    add_quad(mesh, eaves, shade(roof, 0.70));
    return mesh;
}

Mesh make_watch_tower_moon()
{
    Mesh mesh;
    constexpr int sides = 14;
    const auto point = [](double radius, int i, double z) {
        const double angle = Turn * i / sides;
        return Vec3{radius * std::cos(angle), radius * std::sin(angle), z};
    };
    for (int i = 0; i < sides; ++i) {
        add_triangle(mesh, {{{-0.24, 0.26, 0.0}, point(1.0, i + 1, 0.0), point(1.0, i, 0.0)}},
                     shade({224, 226, 214}, 0.85 + (i * 5 % 9) * 0.016));
    }
    add_triangle(mesh, {{{-0.65, 0.12, -0.01}, {-0.49, 0.49, -0.01}, {-0.26, 0.14, -0.01}}}, {182, 191, 189});
    add_triangle(mesh, {{{0.08, -0.47, -0.01}, {0.31, -0.23, -0.01}, {0.51, -0.55, -0.01}}}, {188, 196, 191});
    return mesh;
}

Mesh make_arms_rack()
{
    Mesh mesh;
    constexpr Colour frame{89, 104, 109}, iron{68, 79, 85};
    for (double x : {-3.48, 3.48}) {
        add_box(mesh, {x - 0.40, -2.32, -0.35}, {x + 0.40, -2.15, 0.81}, frame);
        add_box(mesh, {x - 0.095, -2.18, -0.18}, {x + 0.095, 2.05, 0.14}, frame);
        add_beam(mesh, {x, -2.13, 0.68}, {x, -1.28, 0.10}, 0.051, iron);
    }
    for (double y : {-1.66, 0.05, 1.95}) {
        add_box(mesh, {-3.57, y - 0.075, -0.17}, {3.57, y + 0.075, 0.12}, frame);
        for (double x : {-3.47, -1.16, 1.16, 3.47}) {
            add_box(mesh, {x - 0.045, y - 0.045, -0.21}, {x + 0.045, y + 0.045, -0.16}, {146, 145, 125});
        }
    }
    for (int bar = -8; bar <= 8; ++bar) {
        const double x = 0.395 * bar;
        add_box(mesh, {x - 0.020, -1.65, 0}, {x + 0.020, 1.95, 0.054}, iron);
    }
    for (int bar = -3; bar <= 4; ++bar) {
        const double y = 0.414 * bar;
        add_box(mesh, {-3.43, y - 0.025, 0.04}, {3.43, y + 0.025, 0.094}, iron);
    }
    return mesh;
}

Mesh make_resource_straps()
{
    Mesh mesh;
    for (double x : {-0.36, 0.36}) {
        add_box(mesh, {x - 0.041, -0.53, -0.16}, {x + 0.041, 0.53, -0.12}, {128, 99, 72});
        add_box(mesh, {x - 0.061, -0.31, -0.18}, {x + 0.061, -0.22, -0.15}, {167, 149, 112});
        add_box(mesh, {x - 0.035, -0.29, -0.19}, {x + 0.035, -0.24, -0.18}, {70, 61, 53});
    }
    return mesh;
}

Mesh make_dealer_silhouette(Colour colour)
{
    Mesh mesh;
    constexpr Vec3 centre{0.06, 0.67, -0.40};
    constexpr std::array<Vec3, 9> outline{{{-1.04, -1.98, 0.12}, {-1.15, 0.51, 0.0},
        {-0.41, 1.07, -0.12}, {-0.47, 1.62, -0.01}, {-0.19, 2.05, 0.02}, {0.35, 1.93, 0.04},
        {0.53, 1.39, -0.04}, {0.43, 0.96, -0.15}, {1.03, 0.43, 0.04}}};
    for (std::size_t i = 1; i < outline.size(); ++i) {
        add_triangle(mesh, {centre, outline[i - 1], outline[i]}, shade(colour, 0.84 + (i % 3) * 0.11));
    }
    add_quad(mesh, {outline.back(), {0.88, -1.98, 0.16}, outline.front(), centre}, shade(colour, 0.77));
    return mesh;
}

Mesh make_banner_pole()
{
    Mesh mesh;
    add_beam(mesh, {0.0, -0.14, 0.0}, {0.0, 5.15, 0.0}, 0.073, {108, 79, 59});
    add_beam(mesh, {0.0, 0.10, 0.16}, {0.0, 0.69, 0.11}, 0.085, {84, 77, 71});
    add_ring_strip(mesh, 6, 0.08, 5.08, 0.14, 5.18, {153, 116, 70});
    add_ring_strip(mesh, 6, 0.14, 5.18, 0.0, 5.39, {170, 133, 81});
    for (double y : {4.97, 3.50}) {
        add_box(mesh, {-0.088, y - 0.035, -0.092}, {0.24, y + 0.035, 0.092}, {143, 110, 70});
    }
    return mesh;
}

Mesh make_banner_cloth(double phase)
{
    Mesh mesh;
    constexpr int columns = 12;
    constexpr std::array<double, 7> rows{0.0, 0.07, 0.32, 0.50, 0.68, 0.93, 1.0};
    const auto point = [phase](double u, double v) {
        const double wave = phase - 7.8 * u + v * 1.15;
        const double tail = std::clamp((u - 0.74) / 0.26, 0.0, 1.0) * (1.0 - 2.0 * std::abs(v - 0.50));
        return Vec3{0.14 + 2.45 * u - 0.52 * tail,
                    5.00 - v * 1.54 - 0.27 * u + 0.25 * u * std::sin(wave + 0.5),
                    u * (0.43 * std::sin(wave) + 0.13 * std::sin(2.0 * wave))};
    };
    for (int i = 0; i < columns; ++i) {
        const double u = static_cast<double>(i) / columns;
        const double next = static_cast<double>(i + 1) / columns;
        for (std::size_t row = 1; row < rows.size(); ++row) {
            const bool trim = row == 1 || row == rows.size() - 1;
            const bool emblem = (i >= 4 && i <= 6 && (row == 3 || row == 4)) ||
                                (i == 5 && (row == 2 || row == 5));
            const Colour ink = trim || emblem ? Colour{172, 131, 81} : Colour{133, 47, 49};
            const auto colour = shade(ink, 0.91 + 0.19 * std::cos(phase - u * 7.8 + rows[row] * 1.15));
            const auto top_left = point(u, rows[row - 1]);
            const auto bottom_left = point(u, rows[row]);
            const auto bottom_right = point(next, rows[row]);
            const auto top_right = point(next, rows[row - 1]);
            add_quad(mesh, {top_right, bottom_right, bottom_left, top_left}, colour);
        }
    }
    return mesh;
}

Mesh make_musket()
{
    Mesh mesh;
    const auto wood = Colour{138, 77, 45};
    const auto metal = Colour{113, 115, 113};
    constexpr std::array<Graphics::Vec2, 8> stock{{
        {-2.02, 0.025}, {-2.10, 0.32}, {-1.89, 0.45}, {-1.28, 0.33},
        {-0.90, 0.17}, {1.44, 0.19}, {1.44, 0.09}, {-1.02, 0.05}
    }};
    const auto point = [](Graphics::Vec2 xy, double depth) { return Vec3{xy.x, xy.y, depth}; };
    const auto front = [&](std::size_t i) { return point(stock[i], -0.115); };
    const auto back = [&](std::size_t i) { return point(stock[i], 0.115); };
    add_quad(mesh, {front(0), front(1), front(2), front(3)}, shade(wood, 1.16));
    add_quad(mesh, {front(0), front(3), front(4), front(7)}, wood);
    add_quad(mesh, {front(7), front(4), front(5), front(6)}, shade(wood, 0.92));
    for (std::size_t i = 0; i < stock.size(); ++i) {
        const auto next = (i + 1) % stock.size();
        add_quad(mesh, {front(i), back(i), back(next), front(next)}, shade(wood, 0.74 + (i % 3) * 0.16));
    }
    add_beam(mesh, {-1.06, 0.235, 0.0}, {2.14, 0.235, 0.0}, 0.068, metal);
    constexpr Colour brass{176, 128, 68};
    for (double x : {-0.91, 0.30, 1.35}) {
        add_box(mesh, {x - 0.042, 0.084, -0.124}, {x + 0.042, 0.311, 0.122}, brass);
    }
    add_box(mesh, {-0.79, 0.105, -0.137}, {-0.47, 0.214, -0.115}, shade(metal, 0.90));
    add_beam(mesh, {-1.01, 0.09, -0.03}, {-1.04, -0.025, -0.03}, 0.029, brass);
    add_beam(mesh, {-1.04, -0.025, -0.03}, {-0.69, -0.027, -0.03}, 0.029, brass);
    add_beam(mesh, {-0.69, -0.027, -0.03}, {-0.62, 0.09, -0.03}, 0.029, brass);
    add_beam(mesh, {-2.02, 0.03, 0.0}, {-2.10, 0.32, 0.0}, 0.030, brass);
    return mesh;
}

Mesh make_bookshelf(int arrangement)
{
    Mesh mesh;
    constexpr Colour walnut{94, 58, 42}, edge{126, 80, 52};
    constexpr std::array<Colour, 6> bindings{{
        {133, 77, 66}, {97, 112, 103}, {137, 107, 65}, {78, 88, 112}, {132, 114, 88}, {96, 71, 92}
    }};
    add_box(mesh, {-1.26, -0.06, 0.29}, {1.26, 4.85, 0.46}, shade(walnut, 0.63));
    for (double x : {-1.26, 1.15}) {
        add_box(mesh, {x, -0.07, -0.42}, {x + 0.11, 4.82, 0.33}, walnut);
        add_box(mesh, {x - 0.027, 0.05, -0.47}, {x + 0.138, 4.80, -0.40}, edge);
    }
    add_box(mesh, {-1.35, 4.77, -0.49}, {1.35, 4.96, 0.50}, edge);
    add_box(mesh, {-1.30, -0.03, -0.49}, {1.30, 0.27, 0.42}, walnut);
    for (int row = 0; row < 5; ++row) {
        const double y = 0.23 + row * 0.91;
        add_box(mesh, {-1.16, y - 0.08, -0.43}, {1.16, y, 0.37}, edge);
        double x = -1.07;
        for (int book = 0; book < 9; ++book) {
            const int pattern = book * 17 + row * 7 + arrangement * 19;
            const double width = 0.145 + (pattern % 5) * 0.039;
            const double height = 0.33 + (pattern % 7) * 0.063;
            const double z = -0.34 + (pattern % 4) * 0.052;
            if (pattern % 13 != 0) {
                const auto colour = bindings[(pattern + book / 3) % bindings.size()];
                add_box(mesh, {x, y, z}, {x + width, y + height, 0.25}, colour);
                add_box(mesh, {x + 0.012, y + height * 0.73, z - 0.005},
                        {x + width - 0.012, y + height * 0.73 + 0.023, z}, shade(colour, 1.42));
            }
            x += width + 0.013;
        }
    }
    return mesh;
}

Mesh make_floating_book()
{
    Mesh mesh;
    constexpr Colour binding{143, 83, 59}, paper{190, 168, 126}, gold{216, 171, 102};
    add_box(mesh, {-0.46, -0.55, -0.05}, {0.45, 0.55, 0.17}, paper);
    add_box(mesh, {-0.49, -0.59, -0.10}, {0.50, 0.59, -0.05}, binding);
    add_box(mesh, {-0.49, -0.59, 0.17}, {0.50, 0.59, 0.22}, shade(binding, 0.80));
    add_box(mesh, {-0.50, -0.59, -0.09}, {-0.36, 0.59, 0.22}, shade(binding, 0.80));
    for (double y : {-0.46, 0.46}) {
        add_box(mesh, {-0.49, y - 0.022, -0.107}, {-0.19, y + 0.022, -0.097}, gold);
    }
    add_quad(mesh, {{{-0.22, 0.0, -0.104}, {0.08, 0.32, -0.104},
                    {0.38, 0.0, -0.104}, {0.08, -0.32, -0.104}}}, gold);
    add_quad(mesh, {{{-0.15, 0.0, -0.106}, {0.08, 0.23, -0.106},
                    {0.31, 0.0, -0.106}, {0.08, -0.23, -0.106}}}, shade(binding, 0.84));
    return mesh;
}

Mesh make_round_table(double foot_height)
{
    Mesh mesh;
    constexpr Colour oak{138, 78, 48}, edge{172, 104, 61};
    constexpr std::array<double, 9> cuts{-2.34, -2.12, -1.66, -0.91, 0.0, 0.91, 1.66, 2.12, 2.34};
    constexpr std::array<double, 9> radii{0.0, 0.72, 1.30, 1.61, 1.69, 1.61, 1.30, 0.72, 0.0};
    for (std::size_t i = 1; i < cuts.size(); ++i) {
        const auto point = [&](std::size_t cut, double y, double side) {
            return Vec3{cuts[cut], y, side * radii[cut]};
        };
        const auto a = point(i - 1, -0.63, -1.0);
        const auto b = point(i - 1, -0.63, 1.0);
        const auto c = point(i, -0.63, 1.0);
        const auto d = point(i, -0.63, -1.0);
        add_quad(mesh, {a, b, c, d}, shade(oak, 1.08 - (i % 3) * 0.052));
        add_quad(mesh, {point(i - 1, -0.84, -1.0), a, d, point(i, -0.84, -1.0)}, edge);
        add_quad(mesh, {point(i, -0.84, 1.0), c, b, point(i - 1, -0.84, 1.0)}, shade(edge, 0.77));
        if (i + 1 < cuts.size()) {
            add_box(mesh, {cuts[i] - 0.013, -0.631, -radii[i] + 0.025},
                    {cuts[i] + 0.013, -0.628, radii[i] - 0.025}, shade(oak, 0.61));
        }
    }
    for (double x : {-1.24, 1.24}) {
        for (double z : {-0.88, 0.88}) {
            add_beam(mesh, {x * 1.14, foot_height, z * 1.16}, {x, -0.75, z}, 0.143, oak);
        }
    }
    for (double z : {-0.86, 0.86}) {
        add_box(mesh, {-1.3, -1.03, z - 0.081}, {1.3, -0.83, z + 0.081}, shade(oak, 0.77));
    }
    return mesh;
}

Mesh make_anvil()
{
    Mesh mesh;
    constexpr Colour iron{100, 112, 118}, steel{144, 157, 160};
    for (double x : {-0.82, 0.82}) {
        add_box(mesh, {x - 0.31, 0.0, -0.55}, {x + 0.31, 0.20, 0.55}, shade(iron, 0.82));
    }
    const auto bevel = [&](double low_y, double low_x, double low_z,
                           double high_y, double high_x, double high_z, Colour tint) {
        const Vec3 a{-low_x, low_y, -low_z}, b{low_x, low_y, -low_z};
        const Vec3 c{low_x, low_y, low_z}, d{-low_x, low_y, low_z};
        const Vec3 e{-high_x, high_y, -high_z}, f{high_x, high_y, -high_z};
        const Vec3 g{high_x, high_y, high_z}, h{-high_x, high_y, high_z};
        add_quad(mesh, {a, e, f, b}, tint);
        add_quad(mesh, {b, f, g, c}, shade(tint, 0.79));
        add_quad(mesh, {c, g, h, d}, shade(tint, 0.70));
        add_quad(mesh, {d, h, e, a}, shade(tint, 0.87));
    };
    bevel(0.17, 1.12, 0.50, 0.38, 0.77, 0.36, shade(iron, 0.96));
    bevel(0.38, 0.77, 0.36, 0.71, 0.51, 0.32, shade(iron, 0.78));
    bevel(0.71, 0.51, 0.32, 1.05, 1.12, 0.54, iron);
    add_box(mesh, {-1.31, 1.03, -0.58}, {1.05, 1.26, 0.58}, steel);
    add_box(mesh, {-0.99, 1.26, -0.15}, {-0.72, 1.268, 0.12}, shade(iron, 0.59));
    constexpr Vec3 front{1.04, 1.23, -0.56}, rear{1.04, 1.23, 0.56};
    constexpr Vec3 ridge{1.04, 1.26, 0.0}, base{1.04, 0.91, 0.0}, tip{2.12, 1.20, 0.01};
    add_triangle(mesh, {front, ridge, tip}, shade(steel, 1.17));
    add_triangle(mesh, {ridge, rear, tip}, shade(steel, 0.98));
    add_triangle(mesh, {front, tip, base}, shade(iron, 0.94));
    add_triangle(mesh, {rear, base, tip}, shade(iron, 0.72));
    return mesh;
}

Mesh make_spare_ghost()
{
    Mesh mesh;
    constexpr int sides = 9;
    constexpr std::array<double, 5> heights{-0.67, -0.35, 0.07, 0.51, 0.81};
    constexpr std::array<double, 5> radii{0.37, 0.53, 0.47, 0.36, 0.0};
    const auto point = [&](std::size_t ring, int segment) {
        const double angle = Turn * segment / sides;
        const double flutter = ring == 0 ? 0.15 * std::cos(angle * 3.0) : 0.0;
        auto vertex = polar(radii[ring] + flutter, heights[ring] + flutter * 0.8, angle);
        vertex.x += (4.0 - ring) * (4.0 - ring) * 0.022;
        vertex.z *= 0.86;
        return vertex;
    };
    for (std::size_t ring = 1; ring < heights.size(); ++ring) {
        for (int i = 0; i < sides; ++i) {
            const auto colour = shade({153, 213, 207, 0.42 + ring * 0.11}, 0.87 + (i * 3 % 7) * 0.034);
            add_quad(mesh, {point(ring - 1, i), point(ring, i), point(ring, i + 1), point(ring - 1, i + 1)}, colour);
        }
    }
    for (double x : {-0.10, 0.23}) {
        add_quad(mesh, {{{x - 0.058, 0.22, -0.401}, {x - 0.055, 0.39, -0.401},
                         {x + 0.050, 0.38, -0.401}, {x + 0.061, 0.25, -0.401}}}, {42, 70, 77, 0.91});
    }
    return mesh;
}

Mesh make_bowling_pin()
{
    Mesh mesh;
    constexpr int sides = 8;
    constexpr Colour ceramic{196, 185, 154}, stripe{144, 54, 54};
    add_ring_strip(mesh, sides, 0.115, 0.0, 0.18, 0.15, shade(ceramic, 0.86));
    add_ring_strip(mesh, sides, 0.18, 0.15, 0.17, 0.32, ceramic);
    add_ring_strip(mesh, sides, 0.17, 0.32, 0.082, 0.56, ceramic);
    add_ring_strip(mesh, sides, 0.082, 0.56, 0.084, 0.62, stripe);
    add_ring_strip(mesh, sides, 0.084, 0.62, 0.10, 0.73, ceramic);
    add_ring_strip(mesh, sides, 0.10, 0.73, 0.0, 0.81, ceramic);
    return mesh;
}

Mesh make_kiln()
{
    Mesh mesh;
    constexpr Colour brick{124, 82, 61}, soot{52, 40, 36};
    add_box(mesh, {-0.94, 0.0, -0.80}, {0.94, 0.21, 0.87}, {83, 64, 55});
    add_box(mesh, {-0.83, 0.18, -0.72}, {-0.51, 1.55, 0.79}, brick);
    add_box(mesh, {0.51, 0.18, -0.72}, {0.83, 1.55, 0.79}, shade(brick, 0.88));
    add_box(mesh, {-0.81, 0.20, 0.48}, {0.81, 1.60, 0.83}, soot);
    add_box(mesh, {-0.77, 1.39, -0.61}, {0.77, 1.75, 0.82}, shade(brick, 0.81));
    add_box(mesh, {-0.39, 1.69, 0.15}, {0.39, 2.52, 0.75}, shade(brick, 0.84));
    add_box(mesh, {-0.48, 2.48, 0.075}, {0.48, 2.61, 0.81}, brick);
    for (int course = 0; course < 4; ++course) {
        const double y = 0.23 + course * 0.219;
        const double stagger = course % 2 * 0.027;
        add_box(mesh, {-0.86 - stagger, y, -0.79}, {-0.51, y + 0.20, -0.707}, shade(brick, 0.85 + course * 0.046));
        add_box(mesh, {0.51, y, -0.79}, {0.86 + stagger, y + 0.20, -0.707}, shade(brick, 0.96 + course * 0.041));
    }
    constexpr int voussoirs = 8;
    const auto arch = [](double radius, double degrees, double z) {
        return Vec3{radius * std::cos(degrees), 0.99 + radius * std::sin(degrees), z};
    };
    for (int i = 0; i < voussoirs; ++i) {
        const double start = Turn * 0.5 * i / voussoirs + 0.013;
        const double end = Turn * 0.5 * (i + 1) / voussoirs - 0.013;
        add_quad(mesh, {arch(0.76, end, -0.79), arch(0.76, start, -0.79),
                        arch(0.49, start, -0.79), arch(0.49, end, -0.79)}, shade(brick, 1.10 - (i % 3) * 0.10));
        add_quad(mesh, {arch(0.49, end, -0.79), arch(0.49, start, -0.79),
                        arch(0.49, start, 0.51), arch(0.49, end, 0.51)}, shade(soot, 0.87 + i * 0.032));
    }
    add_box(mesh, {-0.49, 0.22, -0.77}, {0.49, 0.27, 0.51}, {103, 55, 39});
    for (int i = 0; i < 11; ++i) {
        const double x = 0.38 * std::sin(i * 2.31);
        const double z = -0.58 + (i % 5) * 0.18;
        const double size = 0.046 + (i % 4) * 0.018;
        const auto glow = shade({241, 102, 40}, 0.72 + i % 4 * 0.095);
        add_box(mesh, {x - size, 0.27, z - size}, {x + size, 0.31 + size, z + size}, glow);
    }
    add_box(mesh, {-0.52, 0.24, -0.90}, {0.52, 0.32, -0.69}, {131, 75, 51});
    return mesh;
}

Mesh make_clock_tower()
{
    Mesh mesh;
    constexpr Colour stone{104, 101, 103}, trim{135, 128, 121};
    constexpr double face_height = ClockFaceCentre.y;
    constexpr double eave_height = face_height + 1.21;
    add_box(mesh, {-1.37, -0.11, -1.28}, {1.37, face_height - 0.70, 1.28}, shade(stone, 0.87));
    for (int course = 0; course < 15; ++course) {
        const double y = course * 0.45;
        for (int column = 0; column < 4; ++column) {
            const double x = -1.35 + column * 0.68;
            const auto colour = shade(stone, 0.83 + ((course * 7 + column * 3) % 6) * 0.057);
            add_box(mesh, {x + 0.015, y, -1.335}, {x + 0.666, y + 0.426, -1.26}, colour);
            add_box(mesh, {-1.405, y, x + 0.016}, {-1.34, y + 0.426, x + 0.665}, shade(colour, 0.79));
        }
    }
    for (double y : {0.12, 1.03, 3.74, face_height - 1.20, eave_height - 0.09}) {
        add_box(mesh, {-1.49, y, -1.44}, {1.49, y + 0.15, 1.44}, trim);
    }
    add_box(mesh, {-1.33, face_height - 1.18, -1.33}, {1.33, eave_height - 0.02, 1.33}, stone);
    constexpr Vec3 peak{0.0, eave_height + 1.12, 0.08};
    constexpr std::array<Vec3, 4> eaves{{{-1.59, eave_height, -1.54}, {1.59, eave_height, -1.54},
                                         {1.59, eave_height, 1.54}, {-1.59, eave_height, 1.54}}};
    add_quad(mesh, eaves, {61, 57, 64});
    for (std::size_t i = 0; i < eaves.size(); ++i) {
        const auto next = (i + 1) % eaves.size();
        add_triangle(mesh, {eaves[i], peak, eaves[next]}, shade({77, 70, 77}, 1.10 - i * 0.11));
        add_beam(mesh, eaves[i], eaves[next], 0.070, shade(trim, 0.87));
    }
    add_beam(mesh, {0.0, peak.y - 0.05, 0.08}, {0.0, peak.y + 0.43, 0.08}, 0.043, {151, 124, 88});
    const auto dial = [](double radius, double angle, double z) {
        return Vec3{radius * std::cos(angle), ClockFaceCentre.y + radius * std::sin(angle), z};
    };
    constexpr int facets = 24;
    for (int i = 0; i < facets; ++i) {
        const double a = Turn * i / facets;
        const double b = Turn * (i + 1) / facets;
        add_quad(mesh, {dial(0.865, a, -1.365), dial(0.865, b, -1.365), dial(0.98, b, -1.375),
                        dial(0.98, a, -1.375)}, shade({164, 137, 89}, 1.02 - (i % 4) * 0.047));
        add_triangle(mesh, {{{0.0, ClockFaceCentre.y, -1.365}, dial(0.866, b, -1.365), dial(0.866, a, -1.365)}},
                     shade({209, 194, 160}, 0.88 + (i % 5) * 0.022));
    }
    for (int hour = 0; hour < 12; ++hour) {
        const double angle = Turn * hour / 12;
        const double half = hour % 3 == 0 ? 0.043 : 0.024;
        const double inner = hour % 3 == 0 ? 0.61 : 0.69;
        add_quad(mesh, {dial(inner, angle - half, -1.384), dial(inner, angle + half, -1.384),
                        dial(0.79, angle + half, -1.384), dial(0.79, angle - half, -1.384)}, {76, 62, 52});
    }
    return mesh;
}

Mesh make_clock_hand(double length, double width, Colour colour)
{
    Mesh mesh;
    add_quad(mesh, {{{-width, -0.12, 0.0}, {-width * 0.65, length * 0.85, 0.0},
                     {width * 0.65, length * 0.85, 0.0}, {width, -0.12, 0.0}}}, colour);
    add_triangle(mesh, {{{-width * 0.65, length * 0.85, 0.0}, {0.0, length, 0.0},
                         {width * 0.65, length * 0.85, 0.0}}}, colour);
    return mesh;
}

Mesh make_ritual_monolith()
{
    Mesh mesh;
    constexpr std::array<Vec3, 6> bottom{{{-0.68, -0.08, -0.45}, {0.48, -0.08, -0.54}, {0.73, 0.0, -0.06},
                                          {0.45, -0.08, 0.52}, {-0.47, 0.0, 0.55}, {-0.78, -0.08, 0.08}}};
    constexpr std::array<Vec3, 6> top{{{-0.57, 3.57, -0.34}, {0.23, 3.81, -0.43}, {0.48, 3.21, -0.04},
                                       {0.33, 3.45, 0.47}, {-0.33, 3.68, 0.31}, {-0.68, 3.20, 0.04}}};
    for (std::size_t i = 0; i < bottom.size(); ++i) {
        const auto next = (i + 1) % bottom.size();
        const auto colour = shade({100, 87, 98}, 1.10 - i * 0.073);
        add_quad(mesh, {bottom[i], top[i], top[next], bottom[next]}, colour);
        mesh.triangle_colours.back() = shade(colour, 0.85);
        add_triangle(mesh, {{{-0.13, 3.85, 0.0}, top[next], top[i]}}, shade(colour, 1.18));
    }
    return mesh;
}

Mesh make_dead_tree()
{
    Mesh mesh;
    constexpr Colour bark{67, 52, 52};
    const auto limb = [&](Vec3 start, double thick, Vec3 end, double thin) {
        constexpr int facets = 5;
        const auto point = [](Vec3 centre, double radius, int i) {
            const double angle = Turn * (i % facets) / facets + 0.42;
            return Vec3{centre.x + radius * std::cos(angle), centre.y, centre.z + radius * std::sin(angle)};
        };
        for (int i = 0; i < facets; ++i) {
            add_quad(mesh, {point(start, thick, i), point(end, thin, i),
                            point(end, thin, i + 1), point(start, thick, i + 1)},
                     shade(bark, 0.73 + 0.094 * ((i * 3) % facets)));
        }
    };
    constexpr Vec3 foot{0.0, -0.10, 0.0}, knee{-0.20, 1.46, 0.08}, fork{0.16, 2.82, 0.13};
    constexpr Vec3 crown{-0.29, 4.04, -0.04}, high_fork{0.15, 4.96, 0.12};
    limb(foot, 0.49, knee, 0.35);
    limb(knee, 0.35, fork, 0.27);
    limb(fork, 0.27, crown, 0.19);
    limb(crown, 0.19, high_fork, 0.095);
    limb(high_fork, 0.095, {-0.07, 5.81, 0.19}, 0.012);
    limb(high_fork, 0.072, {0.75, 5.31, -0.20}, 0.017);
    const Vec3 low_left{-1.22, 2.79, -0.02}, left_tip{-1.70, 3.48, 0.22};
    const Vec3 right{1.32, 3.57, 0.02}, upper_right{1.73, 4.46, 0.14};
    limb({-0.11, 1.97, 0.06}, 0.22, low_left, 0.14);
    limb(low_left, 0.14, left_tip, 0.073);
    limb(left_tip, 0.073, {-1.56, 4.12, 0.10}, 0.012);
    limb(low_left, 0.094, {-2.01, 3.08, -0.21}, 0.012);
    limb(fork, 0.19, right, 0.13);
    limb(right, 0.13, upper_right, 0.068);
    limb(upper_right, 0.068, {2.14, 4.83, -0.05}, 0.012);
    limb(right, 0.091, {0.98, 4.40, 0.36}, 0.013);
    limb(crown, 0.14, {-0.99, 4.61, -0.34}, 0.069);
    limb({-0.99, 4.61, -0.34}, 0.069, {-1.13, 5.33, -0.04}, 0.012);
    for (double yaw : {0.28, 2.04, 3.62, 5.23}) {
        const auto start = polar(0.79, -0.08, yaw);
        limb(start, 0.055, {0.04, 0.47, 0.02}, 0.24);
    }
    return mesh;
}

Mesh make_ritual_circle(std::mt19937& random)
{
    Mesh mesh;
    constexpr int facets = 32;
    constexpr Colour line{167, 91, 80}, glyph{198, 119, 97};
    for (int i = 0; i < facets; ++i) {
        const double a = Turn * i / facets;
        const double b = Turn * (i + 1) / facets;
        for (double radius : {1.57, 2.22}) {
            add_quad(mesh, {polar(radius, 0.0, a), polar(radius - 0.044, 0.0, a),
                            polar(radius - 0.044, 0.0, b), polar(radius, 0.0, b)}, shade(line, 0.84 + i % 5 * 0.045));
        }
    }
    constexpr std::array<Graphics::Vec2, 7> anchors{{
        {-0.13, -0.19}, {0.0, -0.19}, {0.13, -0.19}, {-0.13, 0.04}, {0.13, 0.04}, {0.0, 0.18}, {0.0, 0.0}
    }};
    std::uniform_int_distribution<std::size_t> pick(0, anchors.size() - 1);
    for (int i = 0; i < 14; ++i) {
        const double angle = Turn * i / 14;
        const auto point = [angle](Graphics::Vec2 p) {
            return Vec3{(1.87 + p.y) * std::cos(angle) + p.x * std::sin(angle), 0.0,
                        (1.87 + p.y) * std::sin(angle) - p.x * std::cos(angle)};
        };
        auto from = pick(random);
        for (int stroke = 0; stroke < 3; ++stroke) {
            const auto to = (from + 1 + pick(random) % (anchors.size() - 1)) % anchors.size();
            add_beam(mesh, point(anchors[from]), point(anchors[to]), 0.018, glyph);
            from = to;
        }
    }
    return mesh;
}

Mesh make_big_bucket()
{
    Mesh mesh;
    constexpr int staves = 14;
    constexpr double base = 0.89, rim = 1.20, top = 1.71;
    constexpr Colour wood{149, 91, 57}, iron{87, 100, 102};
    for (int i = 0; i < staves; ++i) {
        const double a = Turn * i / staves + 0.010;
        const double b = Turn * (i + 1) / staves - 0.010;
        const auto grain = shade(wood, 0.84 + (i * 3 % 6) * 0.062);
        add_quad(mesh, {polar(base, 0.02, a), polar(rim, top, a), polar(rim, top, b), polar(base, 0.02, b)}, grain);
        add_quad(mesh, {polar(base - 0.09, 0.12, b), polar(rim - 0.08, top, b),
                        polar(rim - 0.08, top, a), polar(base - 0.09, 0.12, a)}, shade(grain, 0.63));
        add_quad(mesh, {polar(rim, top, a), polar(rim - 0.08, top, a),
                        polar(rim - 0.08, top, b), polar(rim, top, b)}, shade(grain, 1.31));
        add_triangle(mesh, {{{0.0, 0.12, 0.0}, polar(base - 0.06, 0.12, b),
                              polar(base - 0.06, 0.12, a)}}, shade(wood, 0.62));
    }
    for (double y : {0.22, 1.30}) {
        const double r = base + (rim - base) * y / top + 0.035;
        add_ring_strip(mesh, staves, r, y, r + 0.025, y + 0.15, iron);
        for (int i : {4, 7, 10, 12}) {
            const auto rivet = polar(r + 0.007, y + 0.073, Turn * (i + 0.5) / staves);
            add_box(mesh, {rivet.x - 0.023, rivet.y - 0.023, rivet.z - 0.023},
                    {rivet.x + 0.023, rivet.y + 0.023, rivet.z + 0.023}, {164, 152, 121});
        }
    }
    constexpr int links = 10;
    const auto handle = [](int i) {
        const double angle = Turn * 0.5 * i / links;
        return Vec3{1.20 * std::cos(angle), 1.39 + 1.22 * std::sin(angle), -0.17 + 0.29 * std::sin(angle)};
    };
    for (int i = 0; i < links; ++i) {
        const double gauge = i >= 4 && i <= 5 ? 0.069 : 0.036;
        add_beam(mesh, handle(i), handle(i + 1), gauge, gauge > 0.04 ? shade(wood, 0.74) : iron);
    }
    return mesh;
}

Mesh make_cottage()
{
    Mesh mesh;
    constexpr Colour plaster{217, 185, 133}, timber{110, 70, 49}, roof{163, 80, 53};
    add_box(mesh, {-1.93, -0.25, -1.23}, {1.93, 0.23, 1.26}, {129, 121, 99});
    add_box(mesh, {-1.83, 0.21, -1.15}, {1.83, 2.27, 1.15}, plaster);
    constexpr Vec3 left{-2.08, 2.17, -1.43}, right{2.08, 2.17, -1.43};
    constexpr Vec3 ridge_front{0.03, 3.61, -1.44}, ridge_back{0.03, 3.61, 1.45};
    add_box(mesh, {-1.83, 2.25, -1.15}, {1.83, 2.34, 1.15}, plaster);
    add_triangle(mesh, {{{-1.83, 2.34, -1.15}, {0.03, 3.61, -1.15}, {1.83, 2.34, -1.15}}}, shade(plaster, 0.95));
    add_triangle(mesh, {{{1.83, 2.34, 1.15}, {0.03, 3.61, 1.15}, {-1.83, 2.34, 1.15}}}, shade(plaster, 0.83));
    constexpr Vec3 left_back{-2.08, 2.17, 1.44}, right_back{2.08, 2.17, 1.44};
    const auto underside = [](Vec3 point) { return Vec3{point.x, point.y - 0.082, point.z}; };
    add_quad(mesh, {left, left_back, ridge_back, ridge_front}, shade(roof, 0.91));
    add_quad(mesh, {ridge_front, ridge_back, right_back, right}, roof);
    add_quad(mesh, {underside(ridge_front), underside(ridge_back), underside(left_back), underside(left)}, shade(roof, 0.69));
    add_quad(mesh, {underside(right), underside(right_back), underside(ridge_back), underside(ridge_front)}, shade(roof, 0.61));
    add_quad(mesh, {left, underside(left), underside(left_back), left_back}, shade(roof, 0.78));
    add_quad(mesh, {right_back, underside(right_back), underside(right), right}, shade(roof, 0.78));
    add_beam(mesh, left, ridge_front, 0.067, shade(timber, 0.88));
    add_beam(mesh, ridge_front, right, 0.067, timber);
    add_beam(mesh, {-1.77, 2.24, -1.175}, {1.77, 2.24, -1.175}, 0.054, timber);
    add_beam(mesh, {0.03, 2.24, -1.175}, {0.03, 3.48, -1.175}, 0.056, timber);
    for (double x : {-1.73, 1.73}) {
        add_box(mesh, {x - 0.065, 0.23, -1.20}, {x + 0.065, 2.23, -1.142}, timber);
    }
    add_box(mesh, {-0.43, 0.22, -1.205}, {0.38, 1.66, -1.142}, timber);
    for (int plank = 0; plank < 5; ++plank) {
        const double x = -0.36 + plank * 0.137;
        add_box(mesh, {x, 0.26, -1.224}, {x + 0.127, 1.56, -1.20}, shade(timber, 1.10 + plank % 3 * 0.085));
    }
    add_box(mesh, {0.17, 0.83, -1.26}, {0.22, 0.89, -1.217}, {201, 163, 94});
    add_box(mesh, {-0.57, -0.04, -1.65}, {0.53, 0.15, -1.12}, {151, 139, 113});
    for (double x : {-1.10, 1.10}) {
        add_box(mesh, {x - 0.37, 0.94, -1.23}, {x + 0.37, 1.70, -1.14}, timber);
        add_box(mesh, {x - 0.29, 1.00, -1.24}, {x + 0.29, 1.62, -1.22}, {102, 140, 146});
        add_box(mesh, {x - 0.031, 1.0, -1.254}, {x + 0.031, 1.62, -1.23}, plaster);
        add_box(mesh, {x - 0.29, 1.27, -1.254}, {x + 0.29, 1.33, -1.23}, plaster);
        add_box(mesh, {x - 0.44, 0.88, -1.30}, {x + 0.44, 0.98, -1.14}, shade(timber, 0.89));
    }
    add_box(mesh, {0.78, 2.59, 0.42}, {1.21, 3.69, 0.86}, {127, 102, 88});
    add_box(mesh, {0.73, 3.65, 0.37}, {1.25, 3.79, 0.91}, {159, 125, 102});
    return mesh;
}

Mesh make_open_book()
{
    Mesh mesh;
    constexpr Colour leather{107, 51, 46}, paper{194, 165, 111};
    add_box(mesh, {-1.65, 0.0, 0.076}, {1.65, 2.01, 0.17}, leather);
    add_box(mesh, {-0.145, -0.051, 0.08}, {0.145, 2.065, 0.205}, shade(leather, 0.78));
    for (double side : {-1.0, 1.0}) {
        const double x0 = side < 0.0 ? -1.56 : 0.018;
        const double x1 = side < 0.0 ? -0.018 : 1.56;
        add_box(mesh, {x0, 0.045, -0.018}, {x1, 1.96, 0.090}, paper);
        for (double z : {0.005, 0.033, 0.061}) {
            add_box(mesh, {x0, 0.040, z}, {x1, 0.046, z + 0.005}, shade(paper, 0.74));
        }
    }
    return mesh;
}

Mesh make_mine_rails()
{
    Mesh mesh;
    constexpr int ties = 22;
    constexpr double spacing = 0.52, tie_depth = 0.18;
    constexpr double track_length = (ties - 1) * spacing + tie_depth;
    for (int tie = 0; tie < ties; ++tie) {
        const double z = tie * spacing;
        add_box(mesh, {-0.84, -0.07, z}, {0.84, 0.044, z + tie_depth}, shade({100, 71, 52}, 0.84 + tie % 4 * 0.073));
    }
    for (double x : {-0.58, 0.58}) {
        add_box(mesh, {x - 0.050, 0.018, 0.0}, {x + 0.050, 0.076, track_length}, {98, 103, 104});
        add_box(mesh, {x - 0.027, 0.076, 0.0}, {x + 0.027, 0.112, track_length}, {131, 131, 123});
    }
    return mesh;
}

Mesh make_minecart()
{
    Mesh mesh;
    constexpr Colour iron{91, 101, 102}, wood{130, 86, 59};
    add_box(mesh, {-0.63, 0.30, -0.61}, {0.63, 0.44, 0.61}, shade(iron, 0.90));
    constexpr std::array<Vec3, 4> bottom{{{-0.53, 0.43, -0.52}, {0.53, 0.43, -0.52},
                                          {0.53, 0.43, 0.52}, {-0.53, 0.43, 0.52}}};
    constexpr std::array<Vec3, 4> top{{{-0.76, 1.02, -0.70}, {0.76, 1.02, -0.70},
                                       {0.76, 1.02, 0.70}, {-0.76, 1.02, 0.70}}};
    const auto along = [](Vec3 a, Vec3 b, double t) {
        return Vec3{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
    };
    for (std::size_t edge = 0; edge < top.size(); ++edge) {
        const auto next = (edge + 1) % top.size();
        for (int row = 0; row < 3; ++row) {
            const double low = row / 3.0;
            const double high = (row + 0.94) / 3.0;
            add_quad(mesh, {along(bottom[edge], top[edge], low), along(bottom[edge], top[edge], high),
                            along(bottom[next], top[next], high), along(bottom[next], top[next], low)},
                     shade(wood, 1.03 - edge * 0.085 + row * 0.054));
        }
        add_quad(mesh, {bottom[next], top[next], top[edge], bottom[edge]}, shade(wood, 0.55));
        add_beam(mesh, top[edge], top[next], 0.039, iron);
        add_beam(mesh, bottom[edge], top[edge], 0.041, shade(iron, 0.86));
    }
    for (double x : {-0.58, 0.58}) {
        for (double z : {-0.50, 0.50}) {
            constexpr int facets = 9;
            const auto point = [&](int i, double face) {
                const double angle = Turn * i / facets;
                return Vec3{x + face, 0.30 + 0.194 * std::sin(angle), z + 0.194 * std::cos(angle)};
            };
            for (int i = 0; i < facets; ++i) {
                add_quad(mesh, {point(i, -0.07), point(i, 0.07), point(i + 1, 0.07), point(i + 1, -0.07)}, shade(iron, 0.70));
                add_triangle(mesh, {{{x - 0.07, 0.30, z}, point(i, -0.07), point(i + 1, -0.07)}}, iron);
                add_triangle(mesh, {{{x + 0.07, 0.30, z}, point(i + 1, 0.07), point(i, 0.07)}}, iron);
            }
        }
    }
    for (int i = 0; i < 9; ++i) {
        const double x = 0.33 * std::sin(i * 2.39), z = 0.32 * std::cos(i * 3.71);
        const double size = 0.11 + (i % 4) * 0.033;
        add_box(mesh, {x - size, 0.49, z - size}, {x + size, 0.76 + (i % 4) * 0.048, z + size},
                shade({95, 97, 96}, 0.74 + (i % 5) * 0.10));
    }
    return mesh;
}

Mesh make_mine_support()
{
    Mesh mesh;
    constexpr Colour wood{100, 66, 48}, strap{82, 84, 83};
    for (double x : {-1.67, 1.67}) {
        add_beam(mesh, {x, -0.09, 0.0}, {x * 0.88, 3.29, 0.0}, 0.128, wood);
        add_beam(mesh, {x * 0.93, 2.57, -0.013}, {x * 0.60, 3.21, -0.013}, 0.079, shade(wood, 1.09));
        add_box(mesh, {x * 0.89 - 0.14, 3.04, -0.145}, {x * 0.89 + 0.14, 3.13, -0.095}, strap);
    }
    add_beam(mesh, {-1.83, 3.34, 0.0}, {1.83, 3.34, 0.0}, 0.155, shade(wood, 1.12));
    add_beam(mesh, {1.46, 3.26, 0.0}, {1.46, 3.23, -0.33}, 0.038, strap);
    add_beam(mesh, {1.46, 3.23, -0.33}, {1.46, 2.08, -0.33}, 0.019, strap);
    return mesh;
}

Mesh make_mine_lantern()
{
    Mesh mesh;
    constexpr Colour metal{102, 76, 52};
    add_box(mesh, {-0.19, 0.0, -0.17}, {0.19, 0.09, 0.17}, metal);
    add_box(mesh, {-0.15, 0.09, -0.14}, {0.15, 0.39, 0.14}, {247, 157, 69});
    add_box(mesh, {-0.10, 0.17, -0.143}, {0.10, 0.32, 0.143}, {255, 201, 110});
    add_box(mesh, {-0.20, 0.39, -0.17}, {0.20, 0.47, 0.17}, metal);
    add_box(mesh, {-0.12, 0.47, -0.095}, {0.12, 0.52, 0.095}, shade(metal, 1.15));
    for (double x : {-0.157, 0.157}) {
        for (double z : {-0.145, 0.145}) {
            add_beam(mesh, {x, 0.060, z}, {x, 0.431, z}, 0.018, metal);
        }
    }
    add_beam(mesh, {-0.105, 0.50, 0.0}, {-0.075, 0.64, 0.0}, 0.023, metal);
    add_beam(mesh, {-0.075, 0.64, 0.0}, {0.075, 0.64, 0.0}, 0.023, metal);
    add_beam(mesh, {0.075, 0.64, 0.0}, {0.105, 0.50, 0.0}, 0.023, metal);
    return mesh;
}

Mesh make_pickaxe()
{
    Mesh mesh;
    add_beam(mesh, {0.0, 0.0, 0.0}, {0.0, 1.48, 0.0}, 0.052, {157, 109, 70});
    constexpr Colour iron{131, 136, 131};
    add_beam(mesh, {-0.27, 1.44, 0.0}, {0.25, 1.46, 0.0}, 0.070, iron);
    add_beam(mesh, {-0.27, 1.44, 0.0}, {-0.52, 1.31, 0.0}, 0.053, iron);
    add_beam(mesh, {0.25, 1.46, 0.0}, {0.52, 1.32, 0.0}, 0.047, shade(iron, 0.88));
    return mesh;
}

Mesh make_cemetery_fence()
{
    Mesh mesh;
    constexpr Colour iron{66, 75, 83};
    for (double y : {0.24, 0.94}) {
        add_box(mesh, {-1.08, y, -0.038}, {1.08, y + 0.057, 0.038}, shade(iron, 0.93));
    }
    for (int i = -4; i <= 4; ++i) {
        const double x = i * 0.242;
        add_box(mesh, {x - 0.023, 0.04, -0.028}, {x + 0.023, 1.12, 0.028}, iron);
        add_triangle(mesh, {{{x - 0.067, 1.10, -0.031}, {x, 1.25, -0.031}, {x + 0.067, 1.10, -0.031}}}, shade(iron, 1.16));
        add_triangle(mesh, {{{x + 0.067, 1.10, 0.031}, {x, 1.25, 0.031}, {x - 0.067, 1.10, 0.031}}}, iron);
    }
    for (double x : {-1.08, 1.08}) {
        add_box(mesh, {x - 0.058, -0.08, -0.058}, {x + 0.058, 1.17, 0.058}, iron);
        add_box(mesh, {x - 0.078, 1.14, -0.078}, {x + 0.078, 1.22, 0.078}, shade(iron, 1.18));
    }
    return mesh;
}

Mesh make_gravestone(int variant)
{
    Mesh mesh;
    constexpr Colour stone{121, 133, 133};
    constexpr std::array<Graphics::Vec2, 7> arch{{
        {-0.45, 0.1}, {-0.45, 0.88}, {-0.30, 1.12}, {0.0, 1.24}, {0.30, 1.12}, {0.45, 0.88}, {0.45, 0.10}
    }};
    add_box(mesh, {-0.50, -0.055, -0.29}, {0.50, 0.15, 0.26}, shade(stone, 0.68));
    const auto point = [&](std::size_t i, double z) {
        const auto p = arch[i];
        const double y = variant == 1 && i >= 2 && i <= 4 ? 1.04 : p.y;
        const double x = (variant == 2 ? 0.79 : 1.0) * p.x;
        return Vec3{x, y, z};
    };
    for (std::size_t i = 0; i < arch.size(); ++i) {
        const auto next = (i + 1) % arch.size();
        add_triangle(mesh, {{{0.0, 0.63, -0.16}, point(i, -0.16), point(next, -0.16)}}, shade(stone, 0.88 + i % 3 * 0.045));
        add_quad(mesh, {point(i, -0.16), point(i, 0.15), point(next, 0.15), point(next, -0.16)}, shade(stone, 0.69));
        add_triangle(mesh, {{{0.0, 0.63, 0.15}, point(next, 0.15), point(i, 0.15)}}, shade(stone, 0.73));
    }
    for (int i = 0; i < 3; ++i) {
        add_box(mesh, {-0.19, 0.46 + i * 0.095, -0.169}, {0.18 - 0.039 * (i % 2), 0.486 + i * 0.095, -0.158},
                shade(stone, 0.55));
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
