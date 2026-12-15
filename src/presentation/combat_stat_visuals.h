#pragma once

#include "../game/types.h"
#include "../../rogu_graphics.h"

namespace Rogu {

enum class HealthDisplay { Maximum, Current };
enum class CombatStatLayout { Row, Column };
inline constexpr int CombatStatIconSize = 9;
inline constexpr int CombatStatRowStep = CombatStatIconSize + 2;

inline void draw_combat_stats(int x, int y, const CombatStats& stats,
                              HealthDisplay health = HealthDisplay::Maximum, int scale = 2,
                              CombatStatLayout layout = CombatStatLayout::Row)
{
    constexpr int size = CombatStatIconSize;
    struct Icon
    {
        Graphics::Colour colour;
        std::array<const char*, size> pixels;
    };
    constexpr std::array<Icon, 3> icons{{
        {{230, 119, 121}, {".XX...XX.", "XXXX.XXXX", "XXXXXXXXX", "XXXXXXXXX", ".XXXXXXX.",
                           "..XXXXX..", "...XXX...", "....X....", "........."}},
        {{231, 181, 108}, {".......XX", "......XXX", ".....XXX.", "....XXX..", "..XXXX...",
                           "...XX....", "..X..X...", ".X.......", "XX......."}},
        {{131, 188, 211}, {".XXXXXXX.", ".XXXXXXX.", ".XX...XX.", ".XX...XX.", ".XX...XX.",
                           "..XX.XX..", "..XXXXX..", "...XXX...", "....X...."}}
    }};
    const std::array values{health == HealthDisplay::Current ? stats.health : stats.max_health,
                            stats.attack, stats.defence};
    for (std::size_t i = 0; i < icons.size(); ++i) {
        const auto& icon = icons[i];
        for (int row = 0; row < size; ++row) {
            for (int column = 0; column < size; ++column) {
                if (icon.pixels[row][column] == 'X') {
                    Graphics::draw_ui_rect(x + column * scale, y + (size - 1 - row) * scale,
                                           scale, scale, icon.colour);
                }
            }
        }
        const auto value = std::to_string(values[i]);
        Graphics::draw_ui_text(x + (size + 3) * scale, y + scale,
                               value.c_str(), {240, 224, 187}, scale);
        if (layout == CombatStatLayout::Column) {
            y -= CombatStatRowStep * scale;
        } else {
            x += (size + 11 + 6 * static_cast<int>(value.size())) * scale;
        }
    }
}

} // namespace Rogu
