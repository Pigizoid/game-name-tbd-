#include "main_menu_scene.h"

namespace Rogu {

MainMenuScene::MainMenuScene()
    : SharedSceneHelpers("MAIN MENU", {
          {"PLAY", SceneId::CharacterSelect},
          {"UNLOCKS", SceneId::Unlocks},
          {"SETTINGS", std::nullopt},
          {"QUIT", std::nullopt, SceneAction::QuitRequested}})
{
}

void MainMenuScene::on_button_activated(int index)
{
    if (index == 0 && scene_context().game_state != nullptr) {
        scene_context().game_state->start_new_run();
    }
}

} // namespace Rogu
