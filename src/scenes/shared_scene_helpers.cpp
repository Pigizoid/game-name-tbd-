#include "shared_scene_helpers.h"

#include <iostream>

namespace Rogu {

SharedSceneHelpers::SharedSceneHelpers(const char* scene_title)
    : title(scene_title)
{
}

void SharedSceneHelpers::add_button(const char* label, ButtonBounds bounds,
                                    std::optional<SceneId> destination,
                                    SceneAction action, ButtonClick on_click)
{
    buttons.push_back({label, bounds, destination, action, on_click});
}

void SharedSceneHelpers::enter(const SceneContext& scene_context)
{
    context = scene_context;
    hovered_button_index = -1;
    pressed_button_index = -1;
    mouse_down = false;

    std::cout << "[scene] ENTER " << title << " buttons=" << buttons.size() << '\n';
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        std::cout << "[button] " << title << " index=" << i
                  << " label=\"" << buttons[i].label << "\"\n";
    }
}

void SharedSceneHelpers::leave()
{
}

SceneOutput SharedSceneHelpers::update(const SceneInput& input)
{
    mouse_down = input.left_mouse_down;
    hovered_button_index = -1;
    for (int i = 0; i < static_cast<int>(buttons.size()); ++i) {
        const ButtonBounds& bounds = buttons[i].bounds;
        if (input.mouse_x >= bounds.x && input.mouse_x < bounds.x + bounds.width &&
            input.mouse_y >= bounds.y && input.mouse_y < bounds.y + bounds.height) {
            hovered_button_index = i;
            break;
        }
    }

    if (input.left_mouse_pressed && hovered_button_index >= 0) {
        pressed_button_index = hovered_button_index;
    }
    if (!input.left_mouse_released || pressed_button_index < 0) {
        return {};
    }

    const int released_button = pressed_button_index;
    const bool valid_click = released_button == hovered_button_index;
    pressed_button_index = -1;
    if (!valid_click) {
        return {};
    }

    const ButtonDefinition& button = buttons[released_button];
    if (button.on_click != nullptr) {
        button.on_click(context);
    }
    if (button.action == SceneAction::QuitRequested) {
        return {SceneAction::QuitRequested, std::nullopt,
                SceneTransitionPolicy::Recreate};
    }
    if (button.destination.has_value()) {
        return {button.action, button.destination,
                SceneTransitionPolicy::Recreate};
    }
    if (button.action != SceneAction::None) {
        return {button.action, std::nullopt,
                SceneTransitionPolicy::Recreate};
    }
    return {};
}

void SharedSceneHelpers::draw_buttons() const
{
    for (int i = 0; i < static_cast<int>(buttons.size()); ++i) {
        const ButtonDefinition& button = buttons[i];
        const ButtonBounds& bounds = button.bounds;
        Graphics::Colour colour{55, 105, 165, 1.0};
        if (pressed_button_index == i && mouse_down) {
            colour = {35, 75, 125, 1.0};
        } else if (hovered_button_index == i) {
            colour = {90, 170, 235, 1.0};
        }
        Graphics::draw_ui_rect(bounds.x, bounds.y, bounds.width, bounds.height, colour);
        Graphics::draw_ui_text(bounds.x + 20, bounds.y + bounds.height / 2 - 8,
                               button.label, {255, 255, 255, 1.0}, 3);
    }
}

} // namespace Rogu
