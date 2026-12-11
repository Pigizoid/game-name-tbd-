#include "victory_scene.h"

namespace Rogu {

VictoryScene::VictoryScene()
    : SharedSceneHelpers("VICTORY")
{
    // Button bounds are {x, y, width, height}.
    add_button("CONTINUE ENDLESS", {260, 520, 280, 60}, SceneId::Craft);
    add_button("MAIN MENU", {260, 440, 280, 60}, SceneId::Title);
}

void VictoryScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {30,65,54, 1.0});
    Graphics::draw_ui_text(40, height - 75, "VICTORY", {240, 245, 255, 1.0}, 5);
    draw_buttons();
}

} // namespace Rogu
