#include "event_scene.h"

namespace Rogu {

EventScene::EventScene()
    : SharedSceneHelpers("EVENT")
{
    add_button("CONTINUE TO WELL", {260, 48, 320, 60}, SceneId::Well);
}

SceneOutput EventScene::update(const SceneInput& input)
{
    const auto output = SharedSceneHelpers::update(input);
    auto* state = scene_context().game_state;
    if (output.next_scene == SceneId::Well && (!state || !state->complete_event())) {
        return {};
    }
    return output;
}

void EventScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {24, 35, 31});
    const auto& context = scene_context();
    const auto id = context.game_state ? context.game_state->current_event() : std::nullopt;
    const auto* event = id && context.content ? context.content->find_event(*id) : nullptr;
    Graphics::draw_ui_text(24, height - 59, event ? event->name : scene_title(), {240, 224, 187}, 4);
    draw_buttons();
}

} // namespace Rogu
