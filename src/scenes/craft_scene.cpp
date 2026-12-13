#include "craft_scene.h"

namespace Rogu {

CraftScene::CraftScene()
    : SharedSceneHelpers("CRAFT", "fade-black")
{
    // Button bounds are {x, y, width, height}.
    add_button("CHOOSE BATTLE", {260, 520, 280, 60}, SceneId::BattleRouteSelection);
    add_button("MAIN MENU", {260, 440, 280, 60}, SceneId::Title);
}

void CraftScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {55,45,30, 1.0});
    Graphics::draw_ui_text(40, height - 75, "CRAFT", {240, 245, 255, 1.0}, 5);
    draw_buttons();
}

} // namespace Rogu
