#include "main_menu_scene.h"
#include "scene_ui.h"

namespace Rogu {

MainMenuScene::MainMenuScene()
    : SharedSceneHelpers("MAIN MENU", {
          {"PLAY", SceneId::CharacterSelect, SceneAction::None, 260, 520, 280, 60},
          {"UNLOCKS", SceneId::Unlocks, SceneAction::None, 260, 440, 280, 60},
          {"SETTINGS", std::nullopt, SceneAction::None, 260, 360, 280, 60},
          {"QUIT", std::nullopt, SceneAction::QuitRequested, 260, 280, 280, 60}})
{
}

void MainMenuScene::on_button_activated(int index)
{
    if (index == 0 && scene_context().game_state != nullptr) {
        scene_context().game_state->start_new_run();
    }
}


void MainMenuScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {24,30,48, 1.0});
    Graphics::draw_ui_text(40, height - 75, "MAIN MENU", {240, 245, 255, 1.0}, 5);
    for (int i = 0; i < static_cast<int>(scene_buttons().size()); ++i) {
        draw_scene_button(scene_buttons()[i], i, hovered_button(), pressed_button(), mouse_is_down());
    }
}

} // namespace Rogu
