#include "event_preview.h"

#include "../game/pet_grid_generator.h"
#include "mesh_shapes.h"
#include "outdoor_event_art.h"
#include "resource_visuals.h"
#include "trinket_visuals.h"
#include "ui_shapes.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <random>
#include <utility>

namespace Rogu {
namespace {

using Graphics::Colour;
using Graphics::Mesh;
using Graphics::Transform;
using Graphics::Vec3;
using MeshShapes::add_box;
using MeshShapes::add_quad;
using MeshShapes::add_triangle;
using MeshShapes::shade;

constexpr double Floor = OutdoorEventArt::GroundHeight;
constexpr double Wall = 3.55;
constexpr double FallInterval = 4.4;
constexpr double FallDuration = 1.3;
constexpr Colour Wood{138, 78, 48};
constexpr Colour Trim{172, 104, 61};
constexpr double ShutterDepth = 8.05;
constexpr double ShutterTop = 2.12;
constexpr double PeekInterval = 3.6;
constexpr double DenTripSeconds = 5.8;
constexpr Vec3 TablePosition{0.0, 0.0, 8.4};
constexpr Vec3 CampfirePosition{0.38, Floor, 7.8};
constexpr std::array<Transform, 5> FilingSites{{
    {{-4.18, Floor, 10.1}, {0.0, 0.13, 0.0}}, {{-2.06, Floor, 9.5}, {0.0, 0.07, 0.0}},
    {{0.03, Floor, 9.85}, {0.0, -0.03, 0.0}}, {{2.11, Floor, 9.45}, {0.0, -0.10, 0.0}},
    {{4.16, Floor, 10.1}, {0.0, -0.17, 0.0}}
}};
constexpr std::array<Transform, 6> KennelSites{{
    {{-2.42, Floor, 6.9}, {0.0, -0.53, 0.0}},
    {{1.55, Floor, 9.0}, {0.0, 0.46, 0.0}},
    {{-1.25, Floor, 13.3}, {0.0, 0.29, 0.0}},
    {{5.0, Floor, 15.6}, {0.0, -0.41, 0.0}},
    {{-10.1, Floor, 23.0}, {0.0, 0.55, 0.0}},
    {{0.82, Floor, 26.0}, {0.0, -0.33, 0.0}}
}};

double ease(double t)
{
    return t * t * (3.0 - 2.0 * t);
}

std::mt19937& preview_random()
{
    static std::mt19937 random(std::random_device{}());
    return random;
}

Mesh make_table()
{
    Mesh mesh;
    for (int plank = 0; plank < 6; ++plank) {
        const double z = -1.16 + plank * 0.388;
        const double tone = 1.0 + (plank % 3 - 1) * 0.08;
        add_box(mesh, {-2.35, -0.80, z}, {2.35, -0.63, z + 0.378}, shade(Wood, tone));
    }
    for (double x : {-2.03, 1.76}) {
        for (double z : {-0.93, 0.66}) {
            add_box(mesh, {x, Floor, z}, {x + 0.27, -0.79, z + 0.27}, Wood);
            add_box(mesh, {x - 0.025, Floor, z - 0.025},
                    {x + 0.295, Floor + 0.20, z + 0.295}, shade(Wood, 0.73));
        }
    }
    add_box(mesh, {-2.02, -1.03, -1.0}, {2.02, -0.80, -0.85}, Wood);
    add_box(mesh, {-2.38, -0.82, -1.20}, {2.38, -0.73, -1.14}, Trim);
    return mesh;
}

const Mesh& wooden_table()
{
    static const Mesh table = make_table();
    return table;
}

// The rock and wood rooms share a faceted tunnel shell and staggered wall slabs.
Mesh make_tunnel(Colour stone, Colour ground, bool vaulted, double half_width = Wall)
{
    Mesh mesh;
    const double shoulder = half_width * (2.45 / Wall);
    const std::array<Graphics::Vec2, 6> cross_section{{
        {-half_width, Floor}, {-half_width, 1.75}, {-shoulder, vaulted ? 3.12 : 1.75},
        {shoulder, vaulted ? 3.12 : 1.75}, {half_width, 1.75}, {half_width, Floor}
    }};
    for (std::size_t edge = 1; edge < cross_section.size(); ++edge) {
        const auto a = cross_section[edge - 1];
        const auto b = cross_section[edge];
        for (int section = 0; section < 7; ++section) {
            const double near = 3.0 + 3.0 * section;
            const double far = near + 3.0;
            const double light = 1.0 - section * 0.11 - (edge == 3 ? 0.17 : 0.0);
            add_quad(mesh, {{{a.x, a.y, near}, {b.x, b.y, near},
                             {b.x, b.y, far}, {a.x, a.y, far}}}, shade(stone, light));
        }
    }
    for (int row = 0; row < 5; ++row) {
        const double y = Floor + row * 0.81 + 0.015;
        for (int column = 0; column < 12; ++column) {
            const double z = 3.0 + column * 1.62 + (row % 2) * 0.81;
            const double light = (0.93 - column * 0.048) + ((row + column * 3) % 5) * 0.046;
            for (double x : {-half_width + 0.02, half_width - 0.02}) {
                add_quad(mesh, {{{x, y, z}, {x, y + 0.77, z},
                                 {x, y + 0.77, z + 1.58}, {x, y, z + 1.58}}}, shade(stone, light));
            }
        }
    }
    for (int row = 0; row < 13; ++row) {
        const double z = 2.2 + row * 1.54;
        for (int column = 0; column < 6; ++column) {
            const double x = -half_width + 2.0 * half_width * column / 6.0;
            const double right = x + 2.0 * half_width / 6.0;
            const double light = 1.0 - row * 0.05 + ((row * 3 + column) % 4) * 0.065;
            add_quad(mesh, {{{x, Floor, z}, {x, Floor, z + 1.50},
                             {right - 0.025, Floor, z + 1.50}, {right - 0.025, Floor, z}}},
                     shade(ground, light));
        }
    }
    return mesh;
}

Mesh make_toll_booth()
{
    Mesh mesh;
    constexpr double Front = 7.62;
    constexpr Colour PaleWood{150, 110, 76};
    constexpr Colour DarkWood{91, 62, 50};
    add_box(mesh, {-3.10, Floor, Front}, {-1.04, -0.36, 9.48}, PaleWood);
    add_box(mesh, {-3.10, -0.36, Front}, {-2.78, 0.99, 9.48}, Wood);
    add_box(mesh, {-1.34, -0.36, Front}, {-1.04, 0.99, 9.48}, Wood);
    add_box(mesh, {-2.78, -0.36, 9.26}, {-1.34, 0.99, 9.48}, {44, 32, 29});
    add_box(mesh, {-3.27, -0.50, 7.46}, {-0.88, -0.34, 7.88}, Trim);
    add_box(mesh, {-3.30, 0.98, 7.35}, {-0.84, 1.24, 9.68}, DarkWood);
    add_box(mesh, {-3.19, 1.19, 7.49}, {-0.96, 1.39, 9.57}, Wood);
    for (double y : {-2.08, -1.76, -1.44, -1.12, -0.80}) {
        add_box(mesh, {-3.04, y, Front - 0.013}, {-1.11, y + 0.022, Front}, DarkWood);
    }

    // The barrier closes the lane from the booth to the opposite wall.
    constexpr Colour Iron{62, 67, 67};
    add_box(mesh, {-1.12, Floor, 7.43}, {-0.68, -0.10, 7.88}, Iron);
    add_box(mesh, {2.94, Floor, 7.48}, {3.20, -0.24, 7.81}, Iron);
    for (int section = 0; section < 10; ++section) {
        const double x = -1.18 + section * 0.43;
        const auto colour = section % 2 == 0 ? Colour{170, 73, 54} : Colour{194, 168, 120};
        add_box(mesh, {x, -0.34, 7.37}, {x + 0.43, -0.10, 7.56}, colour);
    }
    add_box(mesh, {-1.14, -0.38, 7.32}, {-0.64, -0.06, 7.41}, Iron);
    return mesh;
}

Mesh make_storehouse()
{
    Mesh mesh;
    constexpr Colour Concrete{77, 81, 79};
    constexpr Colour Metal{105, 120, 123};
    add_box(mesh, {-5.8, Floor, 7.72}, {-2.53, 7.0, 8.0}, Concrete);
    add_box(mesh, {2.53, Floor, 7.72}, {5.8, 7.0, 8.0}, Concrete);
    add_box(mesh, {-2.55, ShutterTop, 7.70}, {2.55, 7.0, 8.0}, Concrete);
    for (double x : {-2.63, 2.47}) {
        add_box(mesh, {x, Floor, 7.65}, {x + 0.17, ShutterTop + 0.33, 8.11}, Metal);
    }
    add_box(mesh, {-2.67, ShutterTop, 7.53}, {2.67, ShutterTop + 0.39, 8.01}, Metal);
    add_box(mesh, {-0.50, ShutterTop + 0.10, 7.51}, {0.50, ShutterTop + 0.21, 7.54}, {210, 191, 141});
    add_box(mesh, {-7.0, Floor - 0.13, 3.0}, {7.0, Floor, 19.0}, {68, 71, 68});
    add_box(mesh, {-2.85, Floor, 8.1}, {-2.60, 2.85, 17.0}, {80, 83, 80});
    add_box(mesh, {2.60, Floor, 8.1}, {2.85, 2.85, 17.0}, {80, 83, 80});
    add_box(mesh, {-2.85, Floor, 16.8}, {2.85, 2.85, 17.0}, {97, 99, 90});
    add_box(mesh, {-2.85, 2.69, 8.0}, {2.85, 2.85, 17.0}, {75, 77, 72});
    add_box(mesh, {-1.25, 2.67, 11.6}, {1.25, 2.71, 11.86}, {221, 206, 159});
    for (double z : {8.0, 10.1, 12.2, 14.3, 16.4}) {
        add_box(mesh, {-2.59, Floor + 0.002, z}, {2.59, Floor + 0.008, z + 0.027}, {55, 59, 57});
    }
    return mesh;
}

Mesh make_shutter()
{
    Mesh mesh;
    constexpr int Slats = 16;
    constexpr double Spacing = (ShutterTop - Floor) / Slats;
    add_box(mesh, {-2.53, Floor, -0.06}, {2.53, ShutterTop, 0.11}, {65, 76, 81});
    for (int i = 0; i < Slats; ++i) {
        const double y = Floor + i * Spacing;
        const int tone = 3 * (i % 3);
        add_box(mesh, {-2.50, y + 0.024, -0.14}, {2.50, y + Spacing - 0.025, -0.06},
                {105 + tone, 121 + tone, 128 + tone});
    }
    add_box(mesh, {-2.54, Floor, -0.20}, {2.54, Floor + 0.14, 0.13}, {61, 72, 78});
    return mesh;
}

double field_height(double x, double z, bool grassy)
{
    if (!grassy) {
        return Floor + 0.055 * std::sin(x * 0.7 + z * 0.5);
    }
    const double hills = 0.62 + 0.57 * std::sin(x * 0.20 + z * 0.075) + 0.28 * std::cos(x * 0.32 - z * 0.15);
    return Floor + hills * std::clamp((z - 7.0) / 11.0, 0.0, 2.7);
}

Mesh make_field(bool grassy, std::optional<Colour> ground_colour = std::nullopt)
{
    Mesh mesh;
    const Colour base = ground_colour.value_or(grassy ? Colour{91, 153, 53} : Colour{83, 65, 55});
    const double step = grassy ? 2.1 : 1.55;
    const auto ground = [grassy](double x, double z) { return Vec3{x, field_height(x, z, grassy), z}; };
    for (int row = 0; row < 20; ++row) {
        const double z = 3.1 + step * row;
        for (int column = -14; column < 14; ++column) {
            const double x = step * column;
            const double tone = 0.89 + 0.19 * (0.5 + 0.5 * std::sin(row * 2.36 + column * 1.75));
            add_quad(mesh, {ground(x, z), ground(x, z + step), ground(x + step, z + step), ground(x + step, z)},
                     shade(base, tone));
            mesh.triangle_colours.back() = shade(base, tone * 0.93);
        }
    }
    return mesh;
}

Mesh make_stone_platforms()
{
    Mesh mesh;
    constexpr std::array<Graphics::Vec2, 10> locations{{
        {-3.7, 6.4}, {2.8, 8.3}, {-1.75, 10.8}, {5.8, 13.5}, {0.04, 14.8},
        {-5.5, 17.0}, {3.7, 20.1}, {-2.2, 22.6}, {9.5, 26.4}, {-8.0, 29.0}
    }};
    for (std::size_t i = 0; i < locations.size(); ++i) {
        const auto [x, z] = locations[i];
        const double y = field_height(x, z, true);
        const double half = 0.74 + 0.19 * (i % 3);
        const Colour stone = i % 2 == 0 ? Colour{139, 145, 137} : Colour{150, 147, 132};
        add_box(mesh, {x - half, y - 0.32, z - half}, {x + half, y + 0.22, z + half}, shade(stone, 0.80));
        add_box(mesh, {x - half - 0.08, y + 0.17, z - half - 0.08},
                {x + half + 0.08, y + 0.31, z + half + 0.08}, stone);
    }
    return mesh;
}

Mesh make_kennel(Colour boards)
{
    Mesh mesh;
    const Colour roof = shade(boards, 0.64);
    add_box(mesh, {-0.95, -0.11, -0.72}, {0.95, 0.13, 0.92}, shade(boards, 0.77));
    add_box(mesh, {-0.92, 0.08, -0.66}, {-0.51, 1.24, 0.91}, boards);
    add_box(mesh, {0.51, 0.08, -0.66}, {0.92, 1.24, 0.91}, boards);
    add_box(mesh, {-0.52, 0.08, 0.78}, {0.52, 1.27, 0.91}, {29, 24, 24});
    add_box(mesh, {-0.54, 1.04, -0.69}, {0.54, 1.27, -0.46}, boards);
    for (double y : {0.31, 0.60, 0.88}) {
        add_box(mesh, {-0.91, y, -0.674}, {-0.54, y + 0.024, -0.65}, shade(boards, 0.70));
        add_box(mesh, {0.54, y, -0.674}, {0.91, y + 0.024, -0.65}, shade(boards, 0.70));
    }
    add_triangle(mesh, {{{-0.92, 1.24, -0.67}, {0, 1.87, -0.67}, {0.92, 1.24, -0.67}}}, boards);
    add_triangle(mesh, {{{0.92, 1.24, 0.91}, {0, 1.87, 0.91}, {-0.92, 1.24, 0.91}}}, boards);
    const Vec3 left_front{-1.08, 1.23, -0.87}, left_back{-1.08, 1.23, 1.08};
    const Vec3 ridge_front{0, 1.99, -0.87}, ridge_back{0, 1.99, 1.08};
    const Vec3 right_front{1.08, 1.23, -0.87}, right_back{1.08, 1.23, 1.08};
    add_quad(mesh, {left_front, left_back, ridge_back, ridge_front}, shade(roof, 1.32));
    add_quad(mesh, {ridge_front, ridge_back, right_back, right_front}, shade(roof, 1.66));
    const auto below = [](Vec3 vertex) { vertex.y -= 0.11; return vertex; };
    add_quad(mesh, {below(ridge_front), below(ridge_back), below(left_back), below(left_front)}, roof);
    add_quad(mesh, {below(right_front), below(right_back), below(ridge_back), below(ridge_front)}, roof);
    for (const auto& edge : {std::pair{left_front, ridge_front}, std::pair{ridge_front, right_front},
                             std::pair{right_front, right_back}, std::pair{right_back, ridge_back},
                             std::pair{ridge_back, left_back}, std::pair{left_back, left_front}}) {
        add_quad(mesh, {edge.first, edge.second, below(edge.second), below(edge.first)}, shade(roof, 0.88));
    }
    return mesh;
}

void add_resource_glyph(Mesh& mesh, ResourceId id, double centre_x, double centre_y, double z, double pixel)
{
    const double direction = z < 0.0 ? 1.0 : -1.0;
    draw_resource_pixels(id, [&](int column, int row, Colour colour) {
        const double x = centre_x + (column - 4.5) * pixel * direction;
        const double right = x + pixel * direction;
        const double y = centre_y + (3.5 - row) * pixel;
        add_quad(mesh, {{{x, y, z}, {x, y + pixel, z}, {right, y + pixel, z}, {right, y, z}}}, colour);
    });
}

Mesh make_peeking_pet(const PetGrid& grid)
{
    Mesh mesh;
    const double step = std::min(0.53, 0.93 / std::max(grid.width, grid.height));
    const double half = step * 0.48;
    for (int row = 0; row < grid.height; ++row) {
        for (int column = 0; column < grid.width; ++column) {
            const auto& tile = grid.at({column, row});
            if (!tile) {
                continue;
            }
            const double x = (column + 0.5 - grid.width * 0.5) * step;
            const double y = (grid.height * 0.5 - row - 0.5) * step;
            const double face = half * 0.87;
            add_box(mesh, {x - half, y - half, -0.087}, {x + half, y + half, 0.12}, {128, 127, 108});
            add_box(mesh, {x - face, y - face, -0.102}, {x + face, y + face, -0.085}, {51, 62, 56});
            for (std::size_t slot = 0; slot < tile->sockets.size(); ++slot) {
                const double socket_x = x + (slot % 2 == 0 ? -0.22 : 0.22) * step;
                const double socket_y = y + (slot < 2 ? 0.22 : -0.22) * step;
                const double rim = 0.17 * step;
                add_quad(mesh, {{{socket_x - rim, socket_y - rim, -0.105}, {socket_x - rim, socket_y + rim, -0.105},
                                 {socket_x + rim, socket_y + rim, -0.105}, {socket_x + rim, socket_y - rim, -0.105}}},
                         {28, 35, 33});
                if (tile->sockets[slot]) {
                    add_resource_glyph(mesh, *tile->sockets[slot], socket_x, socket_y, -0.109, 0.030 * step);
                }
            }
        }
    }
    return mesh;
}

std::vector<Mesh> generate_preview_pets(const ContentRegistry* content, std::size_t count)
{
    std::vector<Mesh> pets;
    if (!content) {
        return pets;
    }
    const PetGridGenerator generator(*content);
    if (!generator.can_generate()) {
        return pets;
    }
    pets.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        pets.push_back(make_peeking_pet(generator.generate(preview_random())));
        Graphics::mark_mesh_changed(pets.back());
    }
    return pets;
}

void draw_cloud(double x, double y, double scale, double aspect)
{
    constexpr std::array<Graphics::Vec2, 12> outline{{
        {-1.05, 0.02}, {-0.95, 0.15}, {-0.71, 0.19}, {-0.55, 0.35}, {-0.28, 0.38},
        {-0.08, 0.54}, {0.18, 0.51}, {0.39, 0.37}, {0.64, 0.35}, {0.89, 0.22},
        {1.04, 0.09}, {0.78, -0.025}
    }};
    const auto placed = [&](Graphics::Vec2 p) {
        return Graphics::Vec2{x + p.x * scale, y + p.y * scale * aspect};
    };
    const auto centre = placed({0.02, 0.18});
    for (std::size_t i = 0; i < outline.size(); ++i) {
        const Colour facet = i < 3 || i >= 9 ? Colour{219, 234, 242, 0.90} :
                                               Colour{248, 250, 244, 0.94};
        draw_ui_triangle(centre, placed(outline[i]), placed(outline[(i + 1) % outline.size()]), facet);
    }
}

void draw_field_sky(int width, int height, bool daylight, double time)
{
    for (int band = 0; band < 32; ++band) {
        const double t = band / 31.0;
        const Colour colour = daylight ? Colour{static_cast<int>(139 - 76 * t), static_cast<int>(192 - 58 * t),
                                                 static_cast<int>(228 - 20 * t)} :
                                        Colour{static_cast<int>(46 - 22 * t), static_cast<int>(46 - 20 * t),
                                               static_cast<int>(65 - 27 * t)};
        const int y = band * height / 32;
        Graphics::draw_ui_rect(0, y, width, (band + 1) * height / 32 - y, colour);
    }
    if (daylight) {
        struct Cloud { double start, height, size, speed, aspect; };
        constexpr std::array<Cloud, 5> clouds{{
            {0.09, 0.76, 0.13, 0.022, 0.75}, {0.42, 0.64, 0.081, 0.014, 0.76},
            {0.67, 0.79, 0.15, 0.026, 0.62}, {0.87, 0.59, 0.073, 0.012, 0.72},
            {0.24, 0.56, 0.052, 0.010, 0.65}
        }};
        for (const auto& cloud : clouds) {
            constexpr double margin = 0.18;
            const double x = std::fmod(cloud.start + margin + time * cloud.speed, 1.0 + 2.0 * margin) - margin;
            draw_cloud(x * width, cloud.height * height, cloud.size * width, cloud.aspect);
        }
    } else {
        for (int star = 0; star < 25; ++star) {
            const int x = (star * 113 + 59) * width / 800 % width;
            const int y = height * (55 + (star * 17 % 37)) / 100;
            Graphics::draw_ui_rect(x, y, 2, 2, {177, 179, 191, 0.42});
        }
    }
}

const Mesh& resource_token(ResourceId id)
{
    static std::map<ResourceId, Mesh> meshes;
    if (const auto found = meshes.find(id); found != meshes.end()) {
        return found->second;
    }
    Mesh mesh;
    const auto* visual = find_resource_visual(id);
    const auto ink = visual ? visual->colour : Colour{162, 159, 144};
    add_box(mesh, {-0.41, -0.41, -0.11}, {0.41, 0.41, 0.11}, shade(ink, 0.71));
    add_box(mesh, {-0.35, -0.35, -0.13}, {0.35, 0.35, 0.13}, {29, 36, 34});
    add_resource_glyph(mesh, id, 0.0, 0.0, -0.134, 0.061);
    add_resource_glyph(mesh, id, 0.0, 0.0, 0.134, 0.061);
    return meshes.emplace(id, std::move(mesh)).first->second;
}

void draw_hallway_fog(int width, int height, double time)
{
    for (int band = 0; band < 8; ++band) {
        const double phase = time * (0.24 + band * 0.023) + band * 1.46;
        const int x = static_cast<int>(width * (0.23 + 0.38 * std::sin(phase)));
        const int y = height / 10 + band * height / 16 + static_cast<int>(12 * std::cos(phase));
        const int span = width * (5 + band % 3) / 10;
        Graphics::draw_ui_rect(x, y, span, height / 8, {126, 137, 133, 0.065});
    }
}

Vec3 filing_drawer_position(std::size_t cabinet, std::size_t drawer, double extension)
{
    const auto& site = FilingSites[cabinet];
    const double height = EventPropArt::FilingDrawerBottom + drawer * EventPropArt::FilingDrawerStep;
    return {site.position.x - extension * std::sin(site.rotation.y), site.position.y + height,
            site.position.z - extension * std::cos(site.rotation.y)};
}

template <std::size_t Count>
void submit_trinket_display(Graphics::RenderList& scene, const ContentRegistry* content,
                            const std::array<Transform, Count>& places, std::size_t minimum)
{
    if (!content || content->trinkets().empty()) {
        return;
    }
    const auto& catalogue = content->trinkets();
    std::vector<TrinketDefinition> display;
    std::sample(catalogue.begin(), catalogue.end(), std::back_inserter(display), places.size(), preview_random());
    std::shuffle(display.begin(), display.end(), preview_random());
    const auto count = std::max(display.size(), std::min(minimum, places.size()));
    for (std::size_t i = 0; i < count; ++i) {
        scene.submit(trinket_mesh(display[i % display.size()].appearance), places[i]);
    }
}

void draw_quarry_sky(int width, int height)
{
    for (int band = 0; band < 28; ++band) {
        const double t = band / 27.0;
        const Colour tint{static_cast<int>(177 - 105 * t), static_cast<int>(158 - 79 * t),
                          static_cast<int>(142 - 49 * t)};
        const int y = band * height / 28;
        Graphics::draw_ui_rect(0, y, width, (band + 1) * height / 28 - y, tint);
    }
}

} // namespace

void EventPreview::show(std::optional<EventId> event, const ContentRegistry* content,
                        const std::vector<ResourceId>& inventory,
                        const std::vector<ResourceId>& stored_resources)
{
    if (active == event) {
        return;
    }
    active = event;
    scene.clear();
    scrap.clear();
    pet_meshes.clear();
    time = 0.0;
    falling_piece = 0;

    switch (active.value_or(EventId{})) {
    case EventId::Trader: {
        static const Mesh hall = make_tunnel({47, 52, 50}, {44, 45, 40}, false);
        scene.submit(hall, {});
        scene.submit(wooden_table(), {TablePosition});
        floating_resources[0] = scene.submit(resource_token(StarterResource::TurnStart), {});
        floating_resources[1] = scene.submit(resource_token(StarterResource::Guard), {});
        break;
    }
    case EventId::ScrapHeap: {
        static const Mesh hall = make_tunnel({53, 56, 58}, {51, 50, 47}, true);
        scene.submit(hall, {});
        if (inventory.empty()) {
            break;
        }
        constexpr std::array<Vec3, 10> pile{{
            {3.19, -1.58, 7.1}, {3.14, -1.21, 7.7}, {3.08, -0.72, 8.45},
            {3.26, -1.48, 9.0}, {3.11, -0.91, 9.7}, {3.12, 0.08, 7.8},
            {3.28, 0.51, 8.7}, {3.24, -0.09, 9.35}, {3.32, 0.59, 10.1}, {3.1, 1.1, 10.6}
        }};
        for (double side : {-1.0, 1.0}) {
            for (std::size_t i = 0; i < pile.size(); ++i) {
                const auto& point = pile[i];
                const auto index = scrap.size();
                const Transform transform{{side * point.x, point.y, point.z + (side > 0.0 ? 0.5 : 0.0)},
                                          {0.22 * std::sin(i), -side * 0.54, 0.34 * std::cos(i * 2.0)},
                                          {0.79, 0.79, 0.79}};
                const auto resource = inventory[index % inventory.size()];
                scrap.push_back({scene.submit(resource_token(resource), transform), transform});
            }
        }
        break;
    }
    case EventId::TollTroll: {
        static const Mesh tunnel = make_tunnel({82, 81, 76}, {73, 70, 64}, true);
        static const Mesh booth = make_toll_booth();
        scene.submit(tunnel, {});
        scene.submit(booth, {});
        break;
    }
    case EventId::Storehouse: {
        static const Mesh room = make_storehouse();
        static const Mesh door = make_shutter();
        scene.submit(room, {});
        shutter = scene.submit(door, {{0.0, 0.0, ShutterDepth}});
        constexpr std::array<Graphics::Vec2, 3> piles{{{-1.6, 10.0}, {1.5, 11.9}, {0.18, 13.0}}};
        std::uniform_real_distribution<double> scatter(-0.49, 0.49);
        auto& random = preview_random();
        const auto count = std::min(stored_resources.size(), std::size_t{18});
        for (std::size_t i = 0; i < count; ++i) {
            const auto centre = piles[i % piles.size()];
            const double offset = static_cast<double>(i / piles.size());
            const Vec3 position{centre.x + scatter(random), Floor + 0.15 + 0.14 * offset,
                                centre.y + scatter(random)};
            scene.submit(resource_token(stored_resources[i]),
                         {position, {0.9 + scatter(random), scatter(random), 3.0 * scatter(random)},
                          {0.64, 0.64, 0.64}});
        }
        break;
    }
    case EventId::Stones: {
        static const Mesh field = make_field(true);
        static const Mesh stones = make_stone_platforms();
        scene.submit(field, {});
        scene.submit(stones, {});
        break;
    }
    case EventId::Kennel: {
        static const Mesh field = make_field(false);
        static const std::array kennels{make_kennel({136, 81, 61}), make_kennel({112, 88, 76}),
                                        make_kennel({125, 94, 69})};
        scene.submit(field, {});
        for (std::size_t i = 0; i < KennelSites.size(); ++i) {
            scene.submit(kennels[i % kennels.size()], KennelSites[i]);
        }
        pet_meshes = generate_preview_pets(content, KennelSites.size());
        if (pet_meshes.empty()) {
            break;
        }
        peek_cycle = 0;
        peek_kennel = std::uniform_int_distribution<std::size_t>(0, KennelSites.size() - 1)(preview_random());
        peeking_pet = scene.submit(pet_meshes[peek_kennel], {{1000.0, 0.0, 8.0}});
        break;
    }
    case EventId::Burrow: {
        static const Mesh field = make_field(true);
        static const Mesh burrow = OutdoorEventArt::make_burrow();
        static const Mesh dust = OutdoorEventArt::make_dust_particle();
        scene.submit(field, {});
        scene.submit(burrow, {});
        for (auto& particle : burrow_dust) {
            particle = scene.submit(dust, {});
        }
        break;
    }
    case EventId::Den: {
        static const Mesh field = make_field(false);
        static const Mesh cave = OutdoorEventArt::make_den_cliff();
        scene.submit(field, {});
        scene.submit(cave, {});
        pet_meshes = generate_preview_pets(content, 6);
        if (!pet_meshes.empty()) {
            den_trips.fill(0);
            for (std::size_t i = 0; i < den_pets.size(); ++i) {
                den_pets[i] = scene.submit(pet_meshes[i], {});
            }
        }
        break;
    }
    case EventId::Trail: {
        static const Mesh field = OutdoorEventArt::make_trail_ground();
        static const Mesh post = OutdoorEventArt::make_trail_sign();
        scene.submit(field, {});
        trail_sign = scene.submit(post, {OutdoorEventArt::TrailSignPosition});
        break;
    }
    case EventId::Rest: {
        static const Mesh field = make_field(false, Colour{35, 30, 29});
        static const Mesh fire_base = EventPropArt::make_campfire_base();
        static const Mesh outer_flame = EventPropArt::make_flame({241, 96, 33}, {253, 148, 46});
        static const Mesh inner_flame = EventPropArt::make_flame({255, 164, 53}, {255, 227, 130});
        static const Mesh ember = EventPropArt::make_flame({244, 106, 38}, {255, 202, 87});
        scene.submit(field, {});
        scene.submit(fire_base, {CampfirePosition});
        for (std::size_t i = 0; i < flames.size(); ++i) {
            flames[i] = scene.submit(i < 3 ? outer_flame : inner_flame, {});
        }
        for (auto& spark : embers) {
            spark = scene.submit(ember, {});
        }
        break;
    }
    case EventId::Workshop: {
        static const Mesh hall = make_tunnel({63, 56, 48}, {57, 49, 39}, false);
        scene.submit(hall, {});
        scene.submit(wooden_table(), {TablePosition});
        constexpr std::array<Transform, 6> places{{
            {{-1.64, -0.628, 7.58}, {0.0, 0.21, 0.0}, {1.23, 1.23, 1.23}},
            {{1.56, -0.628, 7.76}, {0.0, -0.29, 0.0}},
            {{2.84, Floor + 0.01, 7.46}, {0.0, 0.48, 0.0}, {0.84, 0.84, 0.84}},
            {{-0.65, -0.628, 8.29}, {0.0, -0.44, 0.0}},
            {{0.66, -0.628, 8.42}, {0.0, 0.44, 0.0}, {0.92, 0.92, 0.92}},
            {{-2.76, Floor + 0.01, 7.91}, {0.0, -0.43, 0.0}}
        }};
        submit_trinket_display(scene, content, places, 3);
        break;
    }
    case EventId::Cabinet: {
        static const Mesh hall = make_tunnel({53, 59, 60}, {48, 52, 51}, false, 5.45);
        static const std::array cases{EventPropArt::make_filing_cabinet({86, 104, 109}),
                                      EventPropArt::make_filing_cabinet({96, 110, 100}),
                                      EventPropArt::make_filing_cabinet({104, 107, 108})};
        static const std::array drawers{EventPropArt::make_filing_drawer({107, 129, 135}),
                                        EventPropArt::make_filing_drawer({113, 129, 116}),
                                        EventPropArt::make_filing_drawer({126, 130, 132})};
        scene.submit(hall, {});
        for (std::size_t i = 0; i < FilingSites.size(); ++i) {
            const auto& site = FilingSites[i];
            auto& cabinet = filing_cabinets[i];
            scene.submit(cases[i % cases.size()], site);
            for (std::size_t drawer = 0; drawer < cabinet.drawers.size(); ++drawer) {
                cabinet.drawers[drawer] = scene.submit(drawers[i % drawers.size()],
                                                       {filing_drawer_position(i, drawer, 0.0), site.rotation});
            }
            cabinet.moving_drawer = std::uniform_int_distribution<std::size_t>(0, cabinet.drawers.size() - 1)(preview_random());
            cabinet.start = i * 0.57 + std::uniform_real_distribution<double>(0.03, 0.45)(preview_random());
            cabinet.duration = std::uniform_real_distribution<double>(1.55, 2.90)(preview_random());
        }
        break;
    }
    case EventId::Toymaker: {
        static const Mesh hall = make_tunnel({66, 54, 57}, {57, 48, 51}, false);
        scene.submit(hall, {});
        scene.submit(wooden_table(), {TablePosition});
        constexpr std::array<Transform, 4> trinkets{{
            {{-1.64, -0.628, 8.04}, {0.0, 0.28, 0.0}},
            {{1.55, -0.628, 7.92}, {0.0, -0.39, 0.0}, {1.14, 1.14, 1.14}},
            {{-2.86, Floor + 0.027, 7.72}, {0.0, 0.49, 0.0}},
            {{0.20, -0.628, 9.15}, {0.0, -0.22, 0.0}}
        }};
        submit_trinket_display(scene, content, trinkets, 3);
        if (content) {
            auto resources = content->resource_ids();
            std::shuffle(resources.begin(), resources.end(), preview_random());
            constexpr std::array<Transform, 6> tokens{{
                {{-2.08, -0.49, 7.84}, {1.33, 0.06, 0.44}, {0.69, 0.69, 0.69}},
                {{-0.92, -0.46, 8.30}, {1.27, -0.20, -0.36}, {0.68, 0.68, 0.68}},
                {{0.44, -0.42, 7.89}, {1.13, -0.21, 0.28}, {0.72, 0.72, 0.72}},
                {{1.99, -0.44, 8.72}, {1.21, 0.16, -0.24}, {0.68, 0.68, 0.68}},
                {{2.80, Floor + 0.14, 7.54}, {1.32, 0.09, -0.41}, {0.70, 0.70, 0.70}},
                {{2.58, Floor + 0.33, 8.18}, {0.67, -0.46, 0.34}, {0.76, 0.76, 0.76}}
            }};
            for (std::size_t i = 0; i < std::min(tokens.size(), resources.size()); ++i) {
                scene.submit(resource_token(resources[i]), tokens[i]);
            }
        }
        break;
    }
    case EventId::Quarry: {
        static const Mesh quarry = OutdoorEventArt::make_quarry();
        scene.submit(quarry, {});
        pet_meshes = generate_preview_pets(content, quarry_pets.size());
        if (!pet_meshes.empty()) {
            for (std::size_t i = 0; i < quarry_pets.size(); ++i) {
                quarry_pets[i] = scene.submit(pet_meshes[i], {});
            }
        }
        break;
    }
    case EventId::Pawnshop: {
        static const Mesh hall = make_tunnel({52, 57, 54}, {46, 53, 47}, false);
        static const Mesh stand = EventPropArt::make_trinket_pedestal();
        scene.submit(hall, {});
        scene.submit(wooden_table(), {TablePosition});
        constexpr std::array<Transform, 3> stands{{
            {{-1.47, -0.628, 7.88}, {0.0, 0.13, 0.0}},
            {{-0.12, -0.628, 8.52}, {0.0, -0.17, 0.0}, {1.17, 1.26, 1.17}},
            {{1.30, -0.628, 7.89}, {0.0, 0.37, 0.0}}
        }};
        std::array<Transform, stands.size()> trinkets{};
        for (std::size_t i = 0; i < stands.size(); ++i) {
            scene.submit(stand, stands[i]);
            auto where = stands[i].position;
            where.y += EventPropArt::PedestalHeight * stands[i].scale.y;
            trinkets[i] = {where, stands[i].rotation};
        }
        submit_trinket_display(scene, content, trinkets, stands.size());
        break;
    }
    default:
        return;
    }
    update(0.0);
}

void EventPreview::update(double delta_time)
{
    if (!active) {
        return;
    }
    time += delta_time;
    if (*active == EventId::Trader) {
        for (std::size_t i = 0; i < floating_resources.size(); ++i) {
            const double phase = time * 1.24 + i * 2.75;
            const Vec3 position{(i == 0 ? -1.03 : 1.02) + 0.34 * std::sin(phase),
                                0.48 + 0.31 * std::cos(phase * 1.07), 8.0 + 0.40 * std::sin(phase * 0.91)};
            const Vec3 rotation{phase * 0.61, phase * 0.93, phase * 0.42};
            scene.set_transform(floating_resources[i], {position, rotation});
        }
    } else if (*active == EventId::Storehouse) {
        const double rise = std::clamp((time - 0.3) / 5.4, 0.0, 1.0);
        scene.set_position(shutter, {0.0, (ShutterTop - Floor + 0.08) * ease(rise), ShutterDepth});
    } else if (*active == EventId::Kennel && !pet_meshes.empty()) {
        const auto cycle = static_cast<std::size_t>(time / PeekInterval);
        if (cycle != peek_cycle) {
            peek_cycle = cycle;
            const auto step = std::uniform_int_distribution<std::size_t>(1, KennelSites.size() - 1)(preview_random());
            peek_kennel = (peek_kennel + step) % KennelSites.size();
            scene.set_mesh(peeking_pet, pet_meshes[peek_kennel]);
        }
        const double elapsed = std::fmod(time, PeekInterval) - 0.9;
        const double outward = std::clamp(elapsed / 0.48, 0.0, 1.0);
        const double inward = std::clamp((1.95 - elapsed) / 0.55, 0.0, 1.0);
        const double peek = ease(std::min(outward, inward));
        const auto& site = KennelSites[peek_kennel];
        const double along = 0.30 - 1.22 * peek;
        const double sideways = 0.04 * peek * std::sin(elapsed * 2.6);
        const double yaw = site.rotation.y;
        const Vec3 position{site.position.x + along * std::sin(yaw) + sideways * std::cos(yaw),
                            site.position.y + 0.55 + 0.05 * peek,
                            site.position.z + along * std::cos(yaw) - sideways * std::sin(yaw)};
        scene.set_transform(peeking_pet, {peek > 0.0 ? position : Vec3{1000.0, 0.0, 8.0}, site.rotation});
    } else if (*active == EventId::Burrow) {
        constexpr double lifetime = 3.9;
        for (std::size_t i = 0; i < burrow_dust.size(); ++i) {
            const double phase = std::fmod(time + i * 0.314, lifetime) / lifetime;
            const double sway = std::sin(i * 2.17 + phase * 4.0);
            const Vec3 position{-0.22 + 1.52 * std::sin(i * 6.21 + i * i * 0.19) + sway * phase * 0.49,
                                -0.77 + phase * 2.48 + std::cos(i * 2.73) * 0.19,
                                9.6 - phase * 2.52 + std::sin(i * 4.4) * 0.53};
            const double size = (0.046 + (i % 4) * 0.028) * std::sin(phase * 3.141592653589793);
            scene.set_transform(burrow_dust[i], {position, {phase * 2.0, sway, phase}, {size, size, size}});
        }
    } else if (*active == EventId::Den && !pet_meshes.empty()) {
        const auto& cave = OutdoorEventArt::DenMouth;
        for (std::size_t i = 0; i < den_pets.size(); ++i) {
            const double visit_time = time + i * 1.72 + 1.18;
            const auto trip = static_cast<std::size_t>(visit_time / DenTripSeconds);
            if (trip != den_trips[i]) {
                den_trips[i] = trip;
                const auto pet = std::uniform_int_distribution<std::size_t>(0, pet_meshes.size() - 1)(preview_random());
                scene.set_mesh(den_pets[i], pet_meshes[pet]);
            }
            const double phase = std::fmod(visit_time, DenTripSeconds) / DenTripSeconds;
            const bool departing = (trip + i) % 2 == 0;
            const double progress = departing ? phase : 1.0 - phase;
            const double lane = (static_cast<double>(i) - 1.0) * 0.72;
            const double bend = progress * progress * (i == 2 ? -2.8 : 1.65);
            const double step = std::abs(std::sin(visit_time * 7.3));
            const Vec3 position{cave.x + lane + bend, cave.y + 0.47 + step * 0.082,
                                cave.z + 2.77 - progress * 8.05};
            const double size = 0.83 * ease(std::clamp(progress * 5.2, 0.0, 1.0)) *
                                ease(std::clamp((1.0 - progress) * 7.0, 0.0, 1.0));
            const double yaw = (departing ? 0.35 : -0.32) + 0.09 * std::sin(visit_time * 7.3);
            scene.set_transform(den_pets[i], {position, {0.0, yaw, 0.052 * std::sin(visit_time * 7.3)}, {size, size, size}});
        }
    } else if (*active == EventId::Trail) {
        const double sway = 0.067 * std::sin(time * 1.83) + 0.023 * std::sin(time * 3.28);
        scene.set_rotation(trail_sign, {0.031 * std::sin(time * 1.37), 0.10 + sway * 0.8, sway});
    } else if (*active == EventId::Rest) {
        update_campfire();
    } else if (*active == EventId::Cabinet) {
        update_filing_cabinets();
    } else if (*active == EventId::Quarry && !pet_meshes.empty()) {
        update_quarry_pets();
    } else if (*active == EventId::ScrapHeap && !scrap.empty()) {
        const auto cycle = static_cast<std::size_t>(time / FallInterval);
        const auto next_piece = (5 + cycle * 7) % scrap.size();
        if (next_piece != falling_piece) {
            const auto& previous = scrap[falling_piece];
            scene.set_transform(previous.instance, previous.rest);
            falling_piece = next_piece;
        }
        const double elapsed = std::max(0.0, std::fmod(time, FallInterval) - (FallInterval - FallDuration));
        const double fall = elapsed / FallDuration;
        const auto& piece = scrap[falling_piece];
        auto transform = piece.rest;
        transform.position.x *= 1.0 - 0.42 * fall;
        transform.position.y -= 2.8 * fall * fall;
        transform.position.z += 4.6 * fall;
        transform.rotation.x += 4.4 * fall;
        transform.rotation.y += 1.8 * fall;
        transform.rotation.z -= 2.6 * fall;
        scene.set_transform(piece.instance, transform);
    }
}

void EventPreview::update_campfire()
{
    for (std::size_t i = 0; i < flames.size(); ++i) {
        const double phase = time * (7.0 + i * 0.6) + i * 2.39;
        const double angle = i * 2.399;
        const double reach = i < 3 ? 0.27 : 0.13;
        const Vec3 position{CampfirePosition.x + reach * std::cos(angle), CampfirePosition.y + 0.38,
                            CampfirePosition.z + reach * std::sin(angle) - (i < 3 ? 0.0 : 0.13)};
        const double spread = 0.72 + 0.12 * std::sin(phase * 0.59);
        const double height = (i < 3 ? 1.26 : 0.88) + 0.18 * std::sin(phase) + 0.075 * std::sin(phase * 2.23);
        scene.set_transform(flames[i], {position, {0.19 * std::cos(phase), angle, 0.18 * std::sin(phase)},
                                       {spread, height, spread}});
    }
    for (std::size_t i = 0; i < embers.size(); ++i) {
        const double lifetime = 1.37 + (i % 7) * 0.14;
        const double elapsed = std::fmod(time + i * 0.318, lifetime);
        const double progress = elapsed / lifetime;
        const double angle = i * 2.399;
        const double spread = 0.17 + progress * (0.45 + (i % 3) * 0.24);
        const Vec3 position{CampfirePosition.x + spread * std::cos(angle + elapsed * 0.84) + progress * 0.38,
                            CampfirePosition.y + 0.68 + progress * (1.28 + (i % 6) * 0.27),
                            CampfirePosition.z + spread * std::sin(angle + elapsed * 0.84)};
        const double flicker = 0.69 + 0.31 * std::sin(time * (14.0 + (i % 7)) + angle);
        const double size = (0.040 + (i % 4) * 0.014) * std::sin(progress * 3.141592653589793) * flicker;
        scene.set_transform(embers[i], {position, {angle, elapsed * 2.0, elapsed}, {size, size, size}});
    }
}

void EventPreview::update_filing_cabinets()
{
    for (std::size_t i = 0; i < filing_cabinets.size(); ++i) {
        auto& cabinet = filing_cabinets[i];
        auto drawer = cabinet.moving_drawer;
        if (time >= cabinet.start + cabinet.duration) {
            scene.set_position(cabinet.drawers[drawer], filing_drawer_position(i, drawer, 0.0));
            const auto step = std::uniform_int_distribution<std::size_t>(1, cabinet.drawers.size() - 1)(preview_random());
            drawer = (drawer + step) % cabinet.drawers.size();
            cabinet.moving_drawer = drawer;
            cabinet.start = time + std::uniform_real_distribution<double>(0.45, 2.25)(preview_random());
            cabinet.duration = std::uniform_real_distribution<double>(1.55, 2.90)(preview_random());
        }
        const double elapsed = time - cabinet.start;
        const double outward = std::clamp(elapsed / 0.42, 0.0, 1.0);
        const double inward = std::clamp((cabinet.duration - elapsed) / 0.45, 0.0, 1.0);
        const double extension = 0.82 * ease(std::min(outward, inward));
        scene.set_position(cabinet.drawers[drawer], filing_drawer_position(i, drawer, extension));
    }
}

void EventPreview::update_quarry_pets()
{
    const auto& ramp = OutdoorEventArt::quarry_route();
    static const auto distance_at = [&] {
        std::array<double, OutdoorEventArt::QuarryRoute{}.size()> distances{};
        for (std::size_t i = 1; i < ramp.size(); ++i) {
            const auto& a = ramp[i - 1];
            const auto& b = ramp[i];
            distances[i] = distances[i - 1] + std::hypot(b.x - a.x, b.z - a.z);
        }
        return distances;
    }();
    const double corner = distance_at[OutdoorEventArt::QuarryFadeCorner];
    for (std::size_t i = 0; i < quarry_pets.size(); ++i) {
        const double pace = 2.34 + (i % 3) * 0.10;
        const double distance = std::fmod(time * pace + (i + 0.72) * distance_at.back() / quarry_pets.size(),
                                          distance_at.back());
        const auto segment_end = std::upper_bound(distance_at.begin(), distance_at.end(), distance) - distance_at.begin();
        const auto& a = ramp[segment_end - 1];
        const auto& b = ramp[segment_end];
        const double progress = (distance - distance_at[segment_end - 1]) / (distance_at[segment_end] - distance_at[segment_end - 1]);
        const double gait = time * 7.8 + i * 2.05;
        constexpr double size = 1.32;
        const Vec3 position{a.x + (b.x - a.x) * progress,
                            a.y + (b.y - a.y) * progress + 0.63 + 0.11 * std::abs(std::sin(gait)),
                            a.z + (b.z - a.z) * progress};
        const double fade_in = ease(std::clamp(distance / 1.9, 0.0, 1.0));
        const double fade_out = 1.0 - ease(std::clamp((distance - corner) / 9.9, 0.0, 1.0));
        scene.set_transform(quarry_pets[i], {position, {0.0, 0.25 * std::tanh(b.x - a.x), 0.04 * std::sin(gait)},
                                              {size, size, size}, fade_in * fade_out});
    }
}

void EventPreview::render(int width, int height) const
{
    switch (active.value_or(EventId{})) {
    case EventId::Stones:
    case EventId::Trail:
    case EventId::Burrow:
        draw_field_sky(width, height, true, time);
        Graphics::render(scene);
        break;
    case EventId::Kennel:
    case EventId::Den:
    case EventId::Rest:
        draw_field_sky(width, height, false, time);
        Graphics::render(scene);
        break;
    case EventId::Trader:
        Graphics::render(scene);
        draw_hallway_fog(width, height, time);
        break;
    case EventId::Quarry:
        draw_quarry_sky(width, height);
        Graphics::render(scene);
        break;
    case EventId::ScrapHeap:
    case EventId::TollTroll:
    case EventId::Storehouse:
    case EventId::Workshop:
    case EventId::Cabinet:
    case EventId::Toymaker:
    case EventId::Pawnshop:
        Graphics::render(scene);
        break;
    default:
        break;
    }
}

} // namespace Rogu
