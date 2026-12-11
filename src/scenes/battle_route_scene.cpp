#include "battle_route_scene.h"

namespace Rogu {

BattleRouteScene::BattleRouteScene()
    : SharedSceneHelpers("CHOOSE A BATTLE")
{
    // Button bounds are {x, y, width, height}.
    add_button("BATTLE 1", {260, 520, 280, 60}, SceneId::Battle);
    add_button("BATTLE 2", {260, 440, 280, 60}, SceneId::Battle);
    add_button("BATTLE 3", {260, 360, 280, 60}, SceneId::Battle);
    add_button("BACK", {260, 280, 280, 60}, SceneId::Craft);
}

void BattleRouteScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {25,45,74, 1.0});
    Graphics::draw_ui_text(40, height - 75, "CHOOSE A BATTLE", {240, 245, 255, 1.0}, 5);
    draw_buttons();
}

} // namespace Rogu
