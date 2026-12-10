#include "battle_scene.h"

namespace Rogu {

BattleScene::BattleScene()
    : SharedSceneHelpers("BATTLE", {
          {"WIN BATTLE", SceneId::Loot},
          {"LOSE BATTLE", SceneId::GameOver}})
{
}

} // namespace Rogu
