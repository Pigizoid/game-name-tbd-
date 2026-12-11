#include "game_over_scene.h"

namespace Rogu {

GameOverScene::GameOverScene()
    : SharedSceneHelpers("GAME OVER")
{
    // Button bounds are {x, y, width, height}.
    add_button("RESTART", {260, 520, 280, 60}, SceneId::CharacterSelect);
    add_button("MAIN MENU", {260, 440, 280, 60}, SceneId::Title);
}

void GameOverScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {58,24,31, 1.0});
    Graphics::draw_ui_text(40, height - 75, "GAME OVER", {240, 245, 255, 1.0}, 5);
    draw_buttons();
}

} // namespace Rogu
