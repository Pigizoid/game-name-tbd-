#include "event_route_scene.h"
#include "scene_ui.h"

namespace Rogu {

EventRouteScene::EventRouteScene()
    : SharedSceneHelpers("CHOOSE AN EVENT", {
          {"EVENT 1", SceneId::Event, SceneAction::None, 260, 520, 280, 60},
          {"EVENT 2", SceneId::Event, SceneAction::None, 260, 440, 280, 60},
          {"EVENT 3", SceneId::Event, SceneAction::None, 260, 360, 280, 60},
          {"BACK", SceneId::Loot, SceneAction::None, 260, 280, 280, 60}})
{
}


void EventRouteScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {33,65,58, 1.0});
    Graphics::draw_ui_text(40, height - 75, "CHOOSE AN EVENT", {240, 245, 255, 1.0}, 5);
    for (int i = 0; i < static_cast<int>(scene_buttons().size()); ++i) {
        draw_scene_button(scene_buttons()[i], i, hovered_button(), pressed_button(), mouse_is_down());
    }
}

} // namespace Rogu
