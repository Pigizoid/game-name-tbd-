#include "main_menu_scene.h"

namespace Rogu {

MainMenuScene::MainMenuScene()
    : SharedSceneHelpers("MAIN MENU")
{
    // Button bounds are {x, y, width, height}.
    add_button("PLAY", {260, 520, 280, 60}, SceneId::CharacterSelect,
               SceneAction::None, [](const SceneContext& context) {
                   if (context.game_state != nullptr) {
                       context.game_state->start_new_run();
                   }
               });
    add_button("UNLOCKS", {260, 440, 280, 60}, SceneId::Unlocks);
    add_button("SETTINGS", {260, 360, 280, 60});
    add_button("QUIT", {260, 280, 280, 60}, std::nullopt, SceneAction::QuitRequested);
}

void MainMenuScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {24,30,48, 1.0});
    Graphics::draw_ui_text(40, height - 75, "MAIN MENU", {240, 245, 255, 1.0}, 5);
    draw_buttons();
}

} // namespace Rogu
