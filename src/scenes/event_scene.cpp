#include "event_scene.h"
#include "scene_ui.h"

namespace Rogu {

EventScene::EventScene()
    : SharedSceneHelpers("EVENT", {
          {"COMPLETE EVENT", SceneId::Well, SceneAction::None, 260, 520, 280, 60},
          {"DISCOVER PET", SceneId::Well, SceneAction::None, 260, 440, 280, 60}})
{
}


void EventScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {38,56,48, 1.0});
    Graphics::draw_ui_text(40, height - 75, "EVENT", {240, 245, 255, 1.0}, 5);
    for (int i = 0; i < static_cast<int>(scene_buttons().size()); ++i) {
        draw_scene_button(scene_buttons()[i], i, hovered_button(), pressed_button(), mouse_is_down());
    }
}

} // namespace Rogu
