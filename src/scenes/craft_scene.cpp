#include "craft_scene.h"

namespace Rogu {

CraftScene::CraftScene()
    : SharedSceneHelpers("CRAFT", {
          {"CHOOSE BATTLE", SceneId::BattleRouteSelection},
          {"MAIN MENU", SceneId::Title}})
{
}

} // namespace Rogu
