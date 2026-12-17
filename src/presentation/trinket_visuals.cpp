#include "trinket_visuals.h"

#include "mesh_shapes.h"

#include <cmath>

namespace Rogu {
namespace {

using Graphics::Colour;
using Graphics::Mesh;
using Graphics::Vec3;

constexpr Colour HatFelt{63, 66, 79};
constexpr Colour HatEdge{135, 143, 158};
constexpr Colour HatBand{166, 72, 88};
constexpr Colour HatBuckle{233, 189, 106};
constexpr Colour GenericMetal{188, 152, 89};

Mesh make_top_hat()
{
    Mesh mesh;
    struct Ring { double x, z, y; };
    constexpr std::array<Ring, 7> profile{{
        {0.36, 0.27, 0.0}, {0.37, 0.28, 0.047}, {0.22, 0.18, 0.072},
        {0.221, 0.181, 0.093}, {0.223, 0.182, 0.177}, {0.25, 0.199, 0.421},
        {0.237, 0.19, 0.456}
    }};
    constexpr std::array<Colour, 6> colours{
        HatEdge, HatFelt, HatFelt, HatBand, HatFelt, HatEdge
    };
    constexpr int sides = 12;
    constexpr double turn = 6.283185307179586;
    const auto point = [](Ring ring, double angle) {
        return Vec3{ring.x * std::cos(angle), ring.y, ring.z * std::sin(angle)};
    };
    for (int side = 0; side < sides; ++side) {
        const double a = turn * side / sides;
        const double b = turn * (side + 1) / sides;
        const double light = 0.85 + (1.0 - std::sin((a + b) / 2.0)) * 0.11;
        for (std::size_t i = 0; i < colours.size(); ++i) {
            MeshShapes::add_quad(mesh, {point(profile[i], a), point(profile[i + 1], a),
                                        point(profile[i + 1], b), point(profile[i], b)},
                                 MeshShapes::shade(colours[i], light));
        }
        MeshShapes::add_triangle(mesh, {{{0, profile.back().y, 0}, point(profile.back(), b), point(profile.back(), a)}},
                                 MeshShapes::shade(HatFelt, 1.18));
        MeshShapes::add_triangle(mesh, {{{0, 0, 0}, point(profile.front(), a), point(profile.front(), b)}}, HatFelt);
    }
    MeshShapes::add_box(mesh, {-0.036, 0.108, -0.197}, {0.036, 0.162, -0.178}, HatBuckle);
    return mesh;
}

} // namespace

void draw_trinket_icon(const ContentRegistry* content, TrinketId id, int x, int y, int scale)
{
    const auto* definition = content ? content->find_trinket(id) : nullptr;
    if (definition && definition->appearance == TrinketAppearance::TopHat) {
        constexpr std::array<const char*, 8> pixels{{
            "..EEEEEEE..",
            "..EFFFFFE..",
            "..EFFFFFE..",
            "..EFFFFFE..",
            "..RRRGRRR..",
            "..RRRGRRR..",
            "EEEEEEEEEEE",
            ".FFFFFFFFF."
        }};
        for (int row = 0; row < static_cast<int>(pixels.size()); ++row) {
            for (int column = 0; column < 11; ++column) {
                const char pixel = pixels[row][column];
                if (pixel == '.') {
                    continue;
                }
                const auto colour = pixel == 'E' ? HatEdge : pixel == 'F' ? HatFelt :
                                    pixel == 'R' ? HatBand : HatBuckle;
                Graphics::draw_ui_rect(x + (column - 5) * scale, y + (3 - row) * scale, scale, scale, colour);
            }
        }
    } else {
        Graphics::draw_ui_rect(x - 3 * scale, y - 2 * scale, 7 * scale, 5 * scale, GenericMetal);
        Graphics::draw_ui_rect(x - 2 * scale, y - scale, 5 * scale, 3 * scale, {104, 78, 52});
    }
}

const Mesh& trinket_mesh(TrinketAppearance appearance)
{
    if (appearance == TrinketAppearance::TopHat) {
        static const Mesh hat = make_top_hat();
        return hat;
    }
    static const Mesh generic = [] {
        Mesh mesh;
        MeshShapes::add_box(mesh, {-0.24, 0.0, -0.20}, {0.24, 0.11, 0.20}, GenericMetal);
        MeshShapes::add_box(mesh, {-0.14, 0.10, -0.12}, {0.14, 0.16, 0.12}, {104, 78, 52});
        return mesh;
    }();
    return generic;
}

} // namespace Rogu
