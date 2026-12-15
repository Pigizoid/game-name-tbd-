#pragma once

#include "resource_visuals.h"
#include "../content/content_registry.h"
#include "../game/game_state.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>

namespace Rogu {

inline constexpr int BattleLootSquare = 46;
inline constexpr int BattleLootStep = BattleLootSquare + 10;

inline void draw_battle_loot(ResourceId resource, int x, int y, bool hovered)
{
    constexpr int glyph_scale = 2;
    constexpr int padding = (BattleLootSquare - ResourceGlyphSize * glyph_scale) / 2;
    Graphics::draw_ui_rect(x, y, BattleLootSquare, BattleLootSquare,
                           hovered ? Graphics::Colour{221, 170, 98} : Graphics::Colour{88, 105, 95});
    Graphics::draw_ui_rect(x + 1, y + 1, BattleLootSquare - 2, BattleLootSquare - 2, {27, 35, 33});
    draw_resource_pixels(resource, [&](int column, int row, Graphics::Colour colour) {
        Graphics::draw_ui_rect(x + padding + column * glyph_scale,
                               y + padding + (ResourceGlyphSize - 1 - row) * glyph_scale,
                               glyph_scale, glyph_scale, colour);
    });
}

inline void draw_battle_loot_card(const ResourceDefinition& item, int x, int y)
{
    constexpr Graphics::Colour Cream{240, 224, 187};
    constexpr Graphics::Colour Gold{221, 170, 98};
    constexpr Graphics::Colour Muted{169, 181, 164};
    Graphics::draw_ui_rect(x, y, 474, 74, Gold);
    Graphics::draw_ui_rect(x + 1, y + 1, 472, 72, {27, 35, 33});
    Graphics::draw_ui_text(x + 12, y + 51, item.name.c_str(), Cream, 2);
    const char* role = item.role == ResourceDefinition::Role::Trigger ? "TRIGGER" : "OUTCOME";
    Graphics::draw_ui_text(x + 410, y + 53, role, Gold, 1);
    constexpr std::size_t columns = 37;
    std::istringstream words(item.description);
    std::string word;
    std::string line;
    int text_y = y + 29;
    while (words >> word) {
        if (!line.empty() && line.size() + 1 + word.size() > columns) {
            Graphics::draw_ui_text(x + 12, text_y, line.c_str(), Muted, 2);
            text_y -= 17;
            line.clear();
        }
        if (!line.empty()) {
            line += ' ';
        }
        line += word;
    }
    Graphics::draw_ui_text(x + 12, text_y, line.c_str(), Muted, 2);
}

inline void draw_enemy_triangle(std::array<Graphics::Vec2, 3> vertices, Graphics::Colour colour)
{
    std::sort(vertices.begin(), vertices.end(), [](auto a, auto b) { return a.y < b.y; });
    const auto edge_x = [](Graphics::Vec2 a, Graphics::Vec2 b, double y) {
        return a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y);
    };
    const auto [bottom, middle, top] = vertices;
    for (int row = static_cast<int>(std::ceil(bottom.y - 0.5)); row + 0.5 < top.y; ++row) {
        const double y = row + 0.5;
        const double a = edge_x(bottom, top, y);
        const double b = y < middle.y ? edge_x(bottom, middle, y) : edge_x(middle, top, y);
        const int left = static_cast<int>(std::ceil(std::min(a, b) - 0.5));
        const int right = static_cast<int>(std::ceil(std::max(a, b) - 0.5));
        if (right > left) {
            Graphics::draw_ui_rect(left, row, right - left, 1, colour);
        }
    }
}

inline void draw_battle_enemy(const BattleEnemy& enemy, int x, int y, int size)
{
    constexpr std::array<Graphics::Colour, 3> colours{{{194, 133, 95}, {138, 172, 158},
                                                       {177, 143, 194}}};
    const auto colour = colours[enemy.visual_seed % colours.size()];
    std::mt19937 random(enemy.visual_seed);
    std::uniform_real_distribution<double> offset(-1.0, 1.0);
    std::uniform_int_distribution<int> shade(-44, 42);
    Graphics::draw_ui_rect(x - size / 2, y - 4, size, 4, {20, 23, 22});
    draw_enemy_triangle({{{x - size * 0.47, double(y)}, {x + size * 0.47, double(y)},
                          {x + size * 0.08 * offset(random), y + size * 0.86}}}, colour);
    for (int i = 1; i < enemy.triangle_count; ++i) {
        const double height = size * (0.22 + (1.0 - double(i) / enemy.triangle_count) * 0.62);
        const double spread = size * (0.12 + 0.28 * (1.0 - height / size));
        const double centre = x + size * 0.18 * offset(random);
        const double base = y + size * 0.13 * (1.0 + offset(random));
        const int tone = shade(random);
        draw_enemy_triangle({{{centre - spread, base},
                              {centre + spread, base + size * 0.09 * offset(random)},
                              {centre + spread * offset(random), base + height * 0.75}}},
                            {colour.r + tone, colour.g + tone, colour.b + tone});
    }
}

} // namespace Rogu
