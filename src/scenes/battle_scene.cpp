#include "battle_scene.h"

namespace Rogu {

BattleScene::BattleScene()
    : SharedSceneHelpers("BATTLE")
{
    // Button bounds are {x, y, width, height}.
    add_button("WIN BATTLE", {260, 520, 280, 60}, SceneId::Loot);
    add_button("LOSE BATTLE", {260, 440, 280, 60}, SceneId::GameOver);
}

void BattleScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {65,28,36, 1.0});
    Graphics::draw_ui_text(40, height - 75, "BATTLE", {240, 245, 255, 1.0}, 5);
    draw_buttons();
}

} // namespace Rogu
