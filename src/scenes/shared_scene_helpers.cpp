#include "shared_scene_helpers.h"

#include "../presentation/ui_shapes.h"

#include <iostream>
#include <stdexcept>

namespace Rogu {

void SceneParticle::draw(double progress, double opacity) const
{
    const double x = origin.x + (destination.x - origin.x) * progress;
    const double y = origin.y + (destination.y - origin.y) * progress;
    auto face = colour;
    face.a *= opacity;
    if (shape == SceneParticleShape::Square) {
        Graphics::draw_ui_rect(static_cast<int>(std::lround(x)) - size / 2,
                               static_cast<int>(std::lround(y)) - size / 2,
                               size, size, face);
        return;
    }

    const double half = size / 2.0;
    const Graphics::Vec2 peak{x, y + half}, left{x - half, y + half / 2},
                         right{x + half, y + half / 2}, centre{x, y},
                         base{x, y - half}, lower_left{x - half, y - half / 2},
                         lower_right{x + half, y - half / 2};
    const Graphics::Colour light{std::min(255, face.r + 28), std::min(255, face.g + 37),
                                std::min(255, face.b + 45), face.a};
    const Graphics::Colour shade{face.r * 3 / 4, face.g * 3 / 4, face.b * 3 / 4, face.a};
    draw_ui_triangle(peak, left, centre, light);
    draw_ui_triangle(peak, centre, right, light);
    draw_ui_triangle(left, centre, base, face);
    draw_ui_triangle(left, base, lower_left, face);
    draw_ui_triangle(centre, right, base, shade);
    draw_ui_triangle(right, lower_right, base, shade);
}

void SharedSceneHelpers::draw_workspace_frame(UiRect bounds, double time, Graphics::Colour surface,
                                              std::optional<UiRect> connected_button)
{
    using Graphics::Vec2;
    Graphics::draw_ui_rect(bounds.x + 4, bounds.y - 5, bounds.width, bounds.height, {16, 23, 22});
    if (connected_button) {
        const auto& button = *connected_button;
        const double x = bounds.x + bounds.width;
        const double y = button.y + button.height / 2.0;
        const Vec2 base{x - 7, y};
        const Vec2 tip{double(button.x + 5), y};
        draw_ui_triangle({x - 7, y + 48}, base, tip, {81, 81, 80});
        draw_ui_triangle(base, {x - 7, y - 48}, tip, {72, 72, 71});
    }
    Graphics::draw_ui_rect(bounds.x, bounds.y, bounds.width, bounds.height, surface);
    constexpr std::array<Vec2, 4> corners{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
    constexpr int segments = 12;
    const auto rim = [&](int index) {
        index %= 4 * segments;
        const auto first = corners[index / segments];
        const auto last = corners[(index / segments + 1) % corners.size()];
        const double t = static_cast<double>(index % segments) / segments;
        return Vec2{first.x + (last.x - first.x) * t, first.y + (last.y - first.y) * t};
    };
    const auto point = [](UiRect area, Vec2 unit) {
        return Vec2{area.x + area.width * unit.x, area.y + area.height * unit.y};
    };
    const UiRect inner_bounds{bounds.x + 16, bounds.y + 16, bounds.width - 32, bounds.height - 32};
    const auto inner = [&](int index) {
        index %= 4 * segments;
        auto location = point(inner_bounds, rim(index));
        location.x += 5.0 * std::sin(time * 1.25 + index * 2.17);
        location.y += 5.0 * std::sin(time * 1.07 + index * 2.63);
        return location;
    };
    for (int index = 0; index < 4 * segments; ++index) {
        const Vec2 outer_a = point(bounds, rim(index));
        const Vec2 outer_b = point(bounds, rim(index + 1));
        const Vec2 inner_a = inner(index);
        const Vec2 inner_b = inner(index + 1);
        const int shade = 77 + static_cast<int>(6 * std::sin(index * 2.19 + time * 0.62));
        draw_ui_triangle(outer_a, outer_b, inner_b, {shade, shade, shade - 1});
        draw_ui_triangle(outer_a, inner_b, inner_a, {shade - 6, shade - 6, shade - 7});
    }
}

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
