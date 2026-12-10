#include "shared_scene_helpers.h"

#include <iostream>
#include <utility>

namespace Rogu {

SharedSceneHelpers::SharedSceneHelpers(
    const char* scene_title, std::vector<ButtonDefinition> scene_buttons)
    : title(scene_title), buttons(std::move(scene_buttons))
{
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

bool SharedSceneHelpers::inside(int x, int y, int button_index) const
{
    const ButtonDefinition& button = buttons[button_index];
    return x >= button.x && x < button.x + button.width &&
           y >= button.y && y < button.y + button.height;
}

SceneOutput SharedSceneHelpers::update(const SceneInput& input)
{
    mouse_down = input.left_mouse_down;
    hovered_button_index = -1;
    for (int i = 0; i < static_cast<int>(buttons.size()); ++i) {
        if (inside(input.mouse_x, input.mouse_y, i)) {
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
    on_button_activated(released_button);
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

void SharedSceneHelpers::on_button_activated(int)
{
}

} // namespace Rogu
