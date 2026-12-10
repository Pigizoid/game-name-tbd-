#include "shared_scene_helpers.h"

#include <cstdio>
#include <iostream>
#include <utility>

namespace Rogu {

namespace {

constexpr int button_x = 260;
constexpr int button_width = 280;
constexpr int button_height = 60;
constexpr int first_button_y = 520;
constexpr int button_gap = 80;

} // namespace

SharedSceneHelpers::SharedSceneHelpers(
    const char* scene_title, std::vector<ButtonDefinition> scene_buttons)
    : title(scene_title), buttons(std::move(scene_buttons))
{
}

void SharedSceneHelpers::enter(const SceneContext& scene_context)
{
    context = scene_context;
    hovered_button = -1;
    pressed_button = -1;
    mouse_is_down = false;
    last_debug_hover = -2;
    last_debug_mouse_down = false;
    last_debug_mouse_x = 0;
    last_debug_mouse_y = 0;

    std::cout << "[scene] ENTER " << title << " buttons=" << buttons.size() << '\n';
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        std::cout << "[button] " << title << " index=" << i
                  << " label=\"" << buttons[i].label << "\"\n";
    }
    std::cout.flush();
}

void SharedSceneHelpers::leave()
{
}

bool SharedSceneHelpers::inside(int x, int y, int button_index) const
{
    const int button_y = first_button_y - button_index * button_gap;
    return x >= button_x && x < button_x + button_width &&
           y >= button_y && y < button_y + button_height;
}

SceneOutput SharedSceneHelpers::update(const SceneInput& input)
{
    mouse_is_down = input.left_mouse_down;
    hovered_button = -1;
    for (int i = 0; i < static_cast<int>(buttons.size()); ++i) {
        if (inside(input.mouse_x, input.mouse_y, i)) {
            hovered_button = i;
            break;
        }
    }

    if (hovered_button != last_debug_hover ||
        input.left_mouse_down != last_debug_mouse_down ||
        input.left_mouse_pressed || input.left_mouse_released) {
        std::cout << "[mouse] scene=" << title
                  << " pos=(" << input.mouse_x << "," << input.mouse_y << ")"
                  << " hover=" << hovered_button
                  << " pressed=" << (input.left_mouse_pressed ? 1 : 0)
                  << " held=" << (input.left_mouse_down ? 1 : 0)
                  << " released=" << (input.left_mouse_released ? 1 : 0)
                  << " active_button=" << pressed_button << '\n';
        std::cout.flush();
        last_debug_hover = hovered_button;
        last_debug_mouse_down = input.left_mouse_down;
    }
    last_debug_mouse_x = input.mouse_x;
    last_debug_mouse_y = input.mouse_y;

    if (input.left_mouse_pressed && hovered_button >= 0) {
        pressed_button = hovered_button;
    }
    if (!input.left_mouse_released || pressed_button < 0) {
        return {};
    }

    const int released_button = pressed_button;
    const bool valid_click = released_button == hovered_button;
    pressed_button = -1;
    if (!valid_click) {
        std::cout << "[button] CANCEL scene=" << title
                  << " pressed_index=" << released_button
                  << " released_over=" << hovered_button << '\n';
        std::cout.flush();
        return {};
    }

    const ButtonDefinition& button = buttons[released_button];
    std::cout << "[button] ACTIVATE scene=" << title
              << " index=" << released_button
              << " label=\"" << button.label << "\"\n";
    std::cout.flush();
    on_button_activated(released_button);

    if (button.action == SceneAction::QuitRequested) {
        return {SceneAction::QuitRequested, std::nullopt,
                SceneTransitionPolicy::Recreate};
    }
    if (button.destination.has_value()) {
        return {button.action, button.destination,
                SceneTransitionPolicy::Recreate};
    }
    return {};
}

void SharedSceneHelpers::on_button_activated(int)
{
}

void SharedSceneHelpers::render()
{
    int screen_width = 0;
    int screen_height = 0;
    Graphics::screen_size(screen_width, screen_height);
    Graphics::draw_ui_rect(0, 0, screen_width, screen_height,
                           {24, 30, 48, 1.0});
    Graphics::draw_ui_text(40, screen_height - 75, title,
                           {240, 245, 255, 1.0}, 5);

    for (int i = 0; i < static_cast<int>(buttons.size()); ++i) {
        const int button_y = first_button_y - i * button_gap;
        Graphics::Colour colour = {55, 105, 165, 1.0};
        if (pressed_button == i && mouse_is_down) {
            colour = {35, 75, 125, 1.0};
        } else if (hovered_button == i) {
            colour = {90, 170, 235, 1.0};
        }
        Graphics::draw_ui_rect(button_x, button_y, button_width,
                               button_height, colour);
        Graphics::draw_ui_text(button_x + 24, button_y + 22,
                               buttons[i].label,
                               {255, 255, 255, 1.0}, 3);
    }

    Graphics::draw_ui_rect(20, 20, screen_width - 40, 70,
                           {0, 0, 0, 0.88});
    Graphics::draw_ui_text(40, 35, "Temporary navigation prototype",
                           {160, 175, 200, 1.0}, 2);
    char debug_text[160] = {};
    std::snprintf(debug_text, sizeof(debug_text),
                  "DEBUG mouse=(%d,%d) hover=%d active=%d down=%d",
                  last_debug_mouse_x, last_debug_mouse_y, hovered_button,
                  pressed_button, mouse_is_down ? 1 : 0);
    Graphics::draw_ui_text(40, 65, debug_text, {255, 240, 80, 1.0}, 2);
}

} // namespace Rogu
