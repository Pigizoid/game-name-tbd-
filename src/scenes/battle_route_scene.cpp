#include "battle_route_scene.h"

namespace Rogu {

BattleRouteScene::BattleRouteScene()
    : SharedSceneHelpers("CHOOSE A BATTLE", {
          {"BATTLE 1", SceneId::Battle},
          {"BATTLE 2", SceneId::Battle},
          {"BATTLE 3", SceneId::Battle},
          {"BACK", SceneId::Craft}})
{
}

} // namespace Rogu
