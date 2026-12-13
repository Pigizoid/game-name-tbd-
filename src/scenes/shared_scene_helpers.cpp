#include "shared_scene_helpers.h"

#include <iostream>
#include <stdexcept>

namespace Rogu {

SharedSceneHelpers::SharedSceneHelpers(const char* scene_title,
                                       std::string_view entry_slug,
                                       std::string_view exit_slug)
    : title(scene_title), entry_effect(transition_effect(entry_slug)),
      exit_effect(transition_effect(exit_slug))
{
}

SharedSceneHelpers::TransitionEffect SharedSceneHelpers::transition_effect(std::string_view slug)
{
    if (slug.empty()) {
        return TransitionEffect::None;
    }
    if (slug == "fade-black") {
        return TransitionEffect::FadeBlack;
    }
    throw std::invalid_argument("Unknown scene transition slug");
}

SharedSceneHelpers::TransitionEffect SharedSceneHelpers::transition_effect(SceneTransitionPhase phase) const
{
    return phase == SceneTransitionPhase::Entry ? entry_effect : exit_effect;
}

double SharedSceneHelpers::transition_duration(SceneTransitionPhase phase) const
{
    constexpr double fade_duration = 0.25;
    return transition_effect(phase) == TransitionEffect::FadeBlack ? fade_duration : 0.0;
}

void SharedSceneHelpers::render_transition(SceneTransitionPhase phase, double progress)
{
    render();
    draw_transition_overlay(phase, progress);
}

void SharedSceneHelpers::draw_transition_overlay(SceneTransitionPhase phase, double progress) const
{
    if (transition_effect(phase) == TransitionEffect::FadeBlack) {
        int width = 0, height = 0;
        Graphics::screen_size(width, height);
        const double opacity = phase == SceneTransitionPhase::Entry ? 1.0 - progress : progress;
        Graphics::draw_ui_rect(0, 0, width, height, {0, 0, 0, opacity});
    }
}

void SharedSceneHelpers::add_button(const char* label, UiRect bounds,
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
        const UiRect& bounds = buttons[i].bounds;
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
        ButtonState state = ButtonState::Idle;
        if (pressed_button_index == i && mouse_down) {
            state = ButtonState::Pressed;
        } else if (hovered_button_index == i) {
            state = ButtonState::Hovered;
        }
        draw_button(button.label, button.bounds, state);
    }
}

void SharedSceneHelpers::draw_button(const char* label, const UiRect& bounds, ButtonState state) const
{
    Graphics::Colour colour{55, 105, 165, 1.0};
    if (state == ButtonState::Pressed) {
        colour = {35, 75, 125, 1.0};
    } else if (state == ButtonState::Hovered) {
        colour = {90, 170, 235, 1.0};
    }
    Graphics::draw_ui_rect(bounds.x, bounds.y, bounds.width, bounds.height, colour);
    Graphics::draw_ui_text(bounds.x + 20, bounds.y + bounds.height / 2 - 8,
                           label, {255, 255, 255, 1.0}, 3);
}

} // namespace Rogu
