#include "event_scene.h"

namespace Rogu {

EventScene::EventScene()
    : SharedSceneHelpers("EVENT")
{
    // Button bounds are {x, y, width, height}.
    add_button("COMPLETE EVENT", {260, 520, 280, 60}, SceneId::Well);
    add_button("DISCOVER PET", {260, 440, 280, 60}, SceneId::Well);
}

void EventScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {38,56,48, 1.0});
    Graphics::draw_ui_text(40, height - 75, "EVENT", {240, 245, 255, 1.0}, 5);
    draw_buttons();
}

} // namespace Rogu
