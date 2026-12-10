#include "loot_scene.h"
#include "scene_ui.h"

namespace Rogu {

LootScene::LootScene()
    : SharedSceneHelpers("LOOT / BATTLE RESULTS", {
          {"CHOOSE EVENT", SceneId::EventRouteSelection, SceneAction::None, 260, 520, 280, 60}})
{
}


void LootScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {64,49,25, 1.0});
    Graphics::draw_ui_text(40, height - 75, "LOOT / BATTLE RESULTS", {240, 245, 255, 1.0}, 5);
    for (int i = 0; i < static_cast<int>(scene_buttons().size()); ++i) {
        draw_scene_button(scene_buttons()[i], i, hovered_button(), pressed_button(), mouse_is_down());
    }
}

} // namespace Rogu
