#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

inline void draw_scene_button(const ButtonDefinition& button, int index,
                              int hovered, int pressed, bool mouse_down)
{
    Graphics::Colour colour{55, 105, 165, 1.0};
    if (pressed == index && mouse_down) {
        colour = {35, 75, 125, 1.0};
    } else if (hovered == index) {
        colour = {90, 170, 235, 1.0};
    }
    Graphics::draw_ui_rect(button.x, button.y, button.width, button.height, colour);
    Graphics::draw_ui_text(button.x + 20, button.y + button.height / 2 - 8,
                           button.label, {255, 255, 255, 1.0}, 3);
}

} // namespace Rogu
