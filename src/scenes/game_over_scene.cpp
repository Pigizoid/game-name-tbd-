#include "game_over_scene.h"

namespace Rogu {

GameOverScene::GameOverScene()
    : SharedSceneHelpers("GAME OVER", {
          {"RESTART", SceneId::CharacterSelect},
          {"MAIN MENU", SceneId::Title}})
{
}

} // namespace Rogu
