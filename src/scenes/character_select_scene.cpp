#include "character_select_scene.h"
#include "scene_ui.h"

namespace Rogu {

CharacterSelectScene::CharacterSelectScene()
    : SharedSceneHelpers("CHARACTER SELECT", {
          {"START RUN", SceneId::Craft, SceneAction::None, 260, 520, 280, 60},
          {"BACK", SceneId::Title, SceneAction::None, 260, 440, 280, 60}})
{
}


void CharacterSelectScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {38,58,78, 1.0});
    Graphics::draw_ui_text(40, height - 75, "CHARACTER SELECT", {240, 245, 255, 1.0}, 5);
    for (int i = 0; i < static_cast<int>(scene_buttons().size()); ++i) {
        draw_scene_button(scene_buttons()[i], i, hovered_button(), pressed_button(), mouse_is_down());
    }
}

} // namespace Rogu
