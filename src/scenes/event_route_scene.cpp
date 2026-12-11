#include "event_route_scene.h"

namespace Rogu {

EventRouteScene::EventRouteScene()
    : SharedSceneHelpers("CHOOSE AN EVENT")
{
    // Button bounds are {x, y, width, height}.
    add_button("EVENT 1", {260, 520, 280, 60}, SceneId::Event);
    add_button("EVENT 2", {260, 440, 280, 60}, SceneId::Event);
    add_button("EVENT 3", {260, 360, 280, 60}, SceneId::Event);
    add_button("BACK", {260, 280, 280, 60}, SceneId::Loot);
}

void EventRouteScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {33,65,58, 1.0});
    Graphics::draw_ui_text(40, height - 75, "CHOOSE AN EVENT", {240, 245, 255, 1.0}, 5);
    draw_buttons();
}

} // namespace Rogu
