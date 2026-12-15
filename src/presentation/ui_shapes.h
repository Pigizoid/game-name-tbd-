#pragma once

#include "../../rogu_graphics.h"

#include <algorithm>
#include <cmath>

namespace Rogu {

inline void draw_ui_triangle(Graphics::Vec2 a, Graphics::Vec2 b, Graphics::Vec2 c,
                             Graphics::Colour colour)
{
    std::array<Graphics::Vec2, 3> vertices{a, b, c};
    std::sort(vertices.begin(), vertices.end(), [](auto left, auto right) { return left.y < right.y; });
    const auto edge_x = [](Graphics::Vec2 start, Graphics::Vec2 end, double y) {
        return start.x + (end.x - start.x) * (y - start.y) / (end.y - start.y);
    };
    const auto [bottom, middle, top] = vertices;
    for (int row = static_cast<int>(std::ceil(bottom.y - 0.5)); row + 0.5 < top.y; ++row) {
        const double y = row + 0.5;
        const double left_edge = edge_x(bottom, top, y);
        const double right_edge = y < middle.y ? edge_x(bottom, middle, y) : edge_x(middle, top, y);
        const int left = static_cast<int>(std::ceil(std::min(left_edge, right_edge) - 0.5));
        const int right = static_cast<int>(std::ceil(std::max(left_edge, right_edge) - 0.5));
        if (right > left) {
            Graphics::draw_ui_rect(left, row, right - left, 1, colour);
        }
    }
}

} // namespace Rogu
