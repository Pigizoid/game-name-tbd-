#pragma once

#include "resource_visuals.h"
#include "ui_shapes.h"
#include "../content/content_registry.h"
#include "../game/game_state.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>
#include <utility>
#include <vector>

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

inline void draw_battle_loot_card(const ResourceDefinition& item, int x, int y, int width = 474,
                                  int height = 74)
{
    constexpr Graphics::Colour Cream{240, 224, 187};
    constexpr Graphics::Colour Gold{221, 170, 98};
    constexpr Graphics::Colour Muted{169, 181, 164};
    const bool expanded = height > 74;
    const int border = expanded ? 2 : 1;
    const int top = y + height;
    Graphics::draw_ui_rect(x, y, width, height, Gold);
    Graphics::draw_ui_rect(x + border, y + border, width - 2 * border, height - 2 * border, {27, 35, 33});
    const char* role = item.role == ResourceDefinition::Role::Trigger ? "TRIGGER" : "OUTCOME";
    if (expanded) {
        draw_battle_resource_icon(item.id, x + 20, top - 64, 46, BattleIconFrame::Highlighted);
        const auto max_name = static_cast<std::size_t>((width - 212) / 18);
        const auto name = item.name.size() <= max_name ? item.name : item.name.substr(0, max_name - 3) + "...";
        Graphics::draw_ui_text(x + 84, top - 51, name.c_str(), Cream, 3);
        Graphics::draw_ui_text(x + width - 116, top - 48, role, Gold, 2);
        Graphics::draw_ui_rect(x + 20, top - 77, width - 40, 1, {88, 105, 95});
    } else {
        Graphics::draw_ui_text(x + 12, top - 23, item.name.c_str(), Cream, 2);
        Graphics::draw_ui_text(x + width - 64, top - 21, role, Gold, 1);
    }

    const int padding = expanded ? 20 : 12;
    const int first_baseline = expanded ? top - 105 : y + 29;
    const auto wrap = [&](std::size_t columns) {
        std::istringstream words(item.description);
        std::vector<std::string> lines;
        std::string word;
        std::string line;
        while (words >> word) {
            if (!line.empty() && line.size() + 1 + word.size() > columns) {
                lines.push_back(std::move(line));
                line.clear();
            }
            if (!line.empty()) {
                line += ' ';
            }
            std::size_t offset = 0;
            while (word.size() - offset > columns) {
                lines.push_back(word.substr(offset, columns));
                offset += columns;
            }
            line.append(word, offset, std::string::npos);
        }
        if (!line.empty()) {
            lines.push_back(std::move(line));
        }
        return lines;
    };
    const auto line_spacing = [](int scale) { return 7 * scale + (scale == 3 ? 4 : 3); };
    int scale = expanded ? 3 : width < 474 ? 1 : 2;
    const int bottom = y + padding / 2;
    const int text_width = width - (expanded ? 2 * padding : 30);
    auto columns = static_cast<std::size_t>(text_width / (6 * scale));
    auto lines = wrap(columns);
    while (expanded && scale > 1 && !lines.empty() &&
           first_baseline - static_cast<int>(lines.size() - 1) * line_spacing(scale) < bottom) {
        --scale;
        columns = static_cast<std::size_t>(text_width / (6 * scale));
        lines = wrap(columns);
    }
    const auto visible_lines = static_cast<std::size_t>(1 + (first_baseline - bottom) / line_spacing(scale));
    if (expanded && lines.size() > visible_lines) {
        lines.resize(visible_lines);
        auto& last = lines.back();
        last.resize(std::min(last.size(), columns - 3));
        last += "...";
    } else if (expanded && lines.size() > 1 && lines.back().size() < columns / 3 &&
               lines.back().find(' ') == std::string::npos) {
        auto& previous = lines[lines.size() - 2];
        const auto split = previous.rfind(' ');
        if (split != std::string::npos && previous.size() - split + lines.back().size() <= columns) {
            lines.back().insert(0, previous.substr(split + 1) + ' ');
            previous.resize(split);
        }
    }
    for (std::size_t i = 0; i < lines.size(); ++i) {
        Graphics::draw_ui_text(x + padding, first_baseline - static_cast<int>(i) * line_spacing(scale),
                               lines[i].c_str(), expanded ? Cream : Muted, scale);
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
