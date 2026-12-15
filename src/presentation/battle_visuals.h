#pragma once

#include "resource_visuals.h"
#include "ui_shapes.h"
#include "../content/content_registry.h"
#include "../game/game_state.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>

namespace Rogu {

inline constexpr int BattleLootSquare = 46;
inline constexpr int BattleLootStep = BattleLootSquare + 10;
inline constexpr Graphics::Colour InactiveOutcomeColour{239, 104, 97};
enum class BattleIconFrame { Normal, Highlighted, Inactive };

inline void draw_battle_resource_icon(ResourceId resource, int x, int y, int size,
                                     BattleIconFrame frame, double opacity = 1.0)
{
    const int glyph_scale = size >= 22 ? 2 : 1;
    const int padding = (size - ResourceGlyphSize * glyph_scale) / 2;
    auto border = frame == BattleIconFrame::Inactive ? InactiveOutcomeColour :
                  frame == BattleIconFrame::Highlighted ? Graphics::Colour{221, 170, 98} :
                  Graphics::Colour{88, 105, 95};
    border.a = opacity;
    // Draw the rim separately so a fading icon's dark interior stays the same opacity.
    Graphics::draw_ui_rect(x, y, size, 1, border);
    Graphics::draw_ui_rect(x, y + size - 1, size, 1, border);
    Graphics::draw_ui_rect(x, y + 1, 1, size - 2, border);
    Graphics::draw_ui_rect(x + size - 1, y + 1, 1, size - 2, border);
    Graphics::draw_ui_rect(x + 1, y + 1, size - 2, size - 2, {27, 35, 33, opacity});
    draw_resource_pixels(resource, [&](int column, int row, Graphics::Colour colour) {
        colour.a = opacity;
        Graphics::draw_ui_rect(x + padding + column * glyph_scale,
                               y + padding + (ResourceGlyphSize - 1 - row) * glyph_scale,
                               glyph_scale, glyph_scale, colour);
    });
}

inline void draw_battle_loot(ResourceId resource, int x, int y, bool hovered)
{
    draw_battle_resource_icon(resource, x, y, BattleLootSquare,
                              hovered ? BattleIconFrame::Highlighted : BattleIconFrame::Normal);
}

inline void draw_battle_loot_card(const ResourceDefinition& item, int x, int y, int width = 474)
{
    constexpr Graphics::Colour Cream{240, 224, 187};
    constexpr Graphics::Colour Gold{221, 170, 98};
    constexpr Graphics::Colour Muted{169, 181, 164};
    Graphics::draw_ui_rect(x, y, width, 74, Gold);
    Graphics::draw_ui_rect(x + 1, y + 1, width - 2, 72, {27, 35, 33});
    Graphics::draw_ui_text(x + 12, y + 51, item.name.c_str(), Cream, 2);
    const char* role = item.role == ResourceDefinition::Role::Trigger ? "TRIGGER" : "OUTCOME";
    Graphics::draw_ui_text(x + width - 64, y + 53, role, Gold, 1);
    const int description_scale = width < 474 ? 1 : 2;
    const int line_height = description_scale == 1 ? 10 : 17;
    const auto columns = static_cast<std::size_t>((width - 30) / (6 * description_scale));
    std::istringstream words(item.description);
    std::string word;
    std::string line;
    int text_y = y + 29;
    while (words >> word) {
        if (!line.empty() && line.size() + 1 + word.size() > columns) {
            Graphics::draw_ui_text(x + 12, text_y, line.c_str(), Muted, description_scale);
            text_y -= line_height;
            line.clear();
        }
        if (!line.empty()) {
            line += ' ';
        }
        line += word;
    }
    Graphics::draw_ui_text(x + 12, text_y, line.c_str(), Muted, description_scale);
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
    draw_ui_triangle({x - size * 0.47, double(y)}, {x + size * 0.47, double(y)},
                     {x + size * 0.08 * offset(random), y + size * 0.86}, colour);
    for (int i = 1; i < enemy.triangle_count; ++i) {
        const double height = size * (0.22 + (1.0 - double(i) / enemy.triangle_count) * 0.62);
        const double spread = size * (0.12 + 0.28 * (1.0 - height / size));
        const double centre = x + size * 0.18 * offset(random);
        const double base = y + size * 0.13 * (1.0 + offset(random));
        const int tone = shade(random);
        draw_ui_triangle({centre - spread, base},
                         {centre + spread, base + size * 0.09 * offset(random)},
                         {centre + spread * offset(random), base + height * 0.75},
                         {colour.r + tone, colour.g + tone, colour.b + tone});
    }
}

} // namespace Rogu
