#include "event_route_scene.h"

#include <algorithm>
#include <string_view>

namespace Rogu {
namespace {

constexpr int OfferCount = static_cast<int>(EventOffers{}.size());
constexpr int BackButton = OfferCount;
constexpr double FadeSeconds = 0.18;
constexpr Graphics::Colour Cream{240, 224, 187};

UiRect button_bounds(int index, int width, int height)
{
    constexpr int margin = 24;
    constexpr int gap = 12;
    if (index == BackButton) {
        constexpr int back_height = 42;
        return {margin, height - margin - back_height, 170, back_height};
    }
    constexpr int button_height = 78;
    const int button_width = (width - margin * 2 - gap * (OfferCount - 1)) / OfferCount;
    const int row_width = button_width * OfferCount + gap * (OfferCount - 1);
    return {(width - row_width) / 2 + index * (button_width + gap),
            (height - button_height) / 2, button_width, button_height};
}

bool contains(UiRect bounds, const SceneInput& input)
{
    return input.mouse_x >= bounds.x && input.mouse_x < bounds.x + bounds.width &&
           input.mouse_y >= bounds.y && input.mouse_y < bounds.y + bounds.height;
}

void draw_route_button(UiRect bounds, const char* label, bool hovered, bool pressed, double opacity)
{
    if (opacity <= 0.0) {
        return;
    }
    const auto outline = hovered ? Graphics::Colour{221, 170, 98, opacity} :
                                   Graphics::Colour{88, 105, 95, opacity};
    const auto surface = pressed ? Graphics::Colour{19, 26, 24, opacity} :
                         hovered ? Graphics::Colour{56, 64, 48, opacity} :
                                   Graphics::Colour{32, 43, 38, opacity};
    constexpr int rim = 2;
    Graphics::draw_ui_rect(bounds.x, bounds.y, bounds.width, rim, outline);
    Graphics::draw_ui_rect(bounds.x, bounds.y + bounds.height - rim, bounds.width, rim, outline);
    Graphics::draw_ui_rect(bounds.x, bounds.y + rim, rim, bounds.height - rim * 2, outline);
    Graphics::draw_ui_rect(bounds.x + bounds.width - rim, bounds.y + rim, rim, bounds.height - rim * 2, outline);
    Graphics::draw_ui_rect(bounds.x + rim, bounds.y + rim, bounds.width - rim * 2,
                           bounds.height - rim * 2, surface);

    const int characters = static_cast<int>(std::string_view(label).size());
    const int scale = std::clamp((bounds.width - 16) / (characters * 6), 1, 2);
    const int text_width = (characters * 6 - 1) * scale;
    auto text_colour = Cream;
    text_colour.a = opacity;
    Graphics::draw_ui_text(bounds.x + (bounds.width - text_width) / 2,
                           bounds.y + (bounds.height - 7 * scale) / 2, label, text_colour, scale);
}

} // namespace

EventRouteScene::EventRouteScene()
    : SharedSceneHelpers("CHOOSE AN EVENT")
{
}

void EventRouteScene::enter(const SceneContext& context)
{
    SharedSceneHelpers::enter(context);
    Graphics::reset_camera();
    preview.show(std::nullopt, nullptr, {});
    hovered = pressed = -1;
    offer_opacity.fill(1.0);
    if (context.game_state && context.content) {
        context.game_state->prepare_event_offers(*context.content);
    }
}

SceneOutput EventRouteScene::update(const SceneInput& input)
{
    auto* state = scene_context().game_state;
    const bool has_offers = state && state->event_offers().has_value();
    int width = 0, height = 0;
    Graphics::screen_size(width, height);

    hovered = -1;
    for (int i = has_offers ? 0 : BackButton; i <= BackButton; ++i) {
        if (contains(button_bounds(i, width, height), input)) {
            hovered = i;
            break;
        }
    }
    const bool previewing = hovered >= 0 && hovered < OfferCount;
    if (state) {
        const auto event = previewing ? std::optional<EventId>{(*state->event_offers())[hovered]} : std::nullopt;
        preview.show(event, scene_context().content, state->resources);
        preview.update(input.delta_time);
    }
    const double fade_step = std::clamp(input.delta_time / FadeSeconds, 0.0, 1.0);
    for (int i = 0; i < OfferCount; ++i) {
        auto& opacity = offer_opacity[i];
        if (i == hovered) {
            opacity = 1.0;
        } else {
            opacity = std::clamp(opacity + (previewing ? -fade_step : fade_step), 0.0, 1.0);
        }
    }

    if (input.left_mouse_pressed) {
        pressed = hovered;
    }
    if (!input.left_mouse_released) {
        return {};
    }
    const int clicked = pressed == hovered ? pressed : -1;
    pressed = -1;
    if (clicked == BackButton) {
        return {SceneAction::BackRequested, SceneId::Loot};
    }
    if (clicked >= 0 && has_offers && state->choose_event((*state->event_offers())[clicked])) {
        return {SceneAction::None, SceneId::Event};
    }
    return {};
}

void EventRouteScene::render()
{
    const auto& context = scene_context();
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {24, 35, 31});
    preview.render(width, height);
    constexpr int title_scale = 4;
    const int title_width = (static_cast<int>(std::string_view(scene_title()).size()) * 6 - 1) * title_scale;
    Graphics::draw_ui_text((width - title_width) / 2, height - 59, scene_title(), Cream, title_scale);

    if (context.game_state && context.content && context.game_state->event_offers()) {
        const auto& offers = *context.game_state->event_offers();
        for (int i = 0; i < OfferCount; ++i) {
            if (const auto* event = context.content->find_event(offers[i])) {
                draw_route_button(button_bounds(i, width, height), event->name, hovered == i,
                                  hovered == i && pressed == i, offer_opacity[i]);
            }
        }
    } else {
        Graphics::draw_ui_text(24, height - 100, "NO EVENTS AVAILABLE", Cream, 2);
    }
    draw_route_button(button_bounds(BackButton, width, height), "BACK TO LOOT", hovered == BackButton,
                      hovered == BackButton && pressed == BackButton, 1.0);
}

} // namespace Rogu
