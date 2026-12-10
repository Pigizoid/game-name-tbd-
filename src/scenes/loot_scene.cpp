#include "loot_scene.h"

namespace Rogu {

LootScene::LootScene()
    : SharedSceneHelpers("LOOT / BATTLE RESULTS", {
          {"CHOOSE EVENT", SceneId::EventRouteSelection}})
{
}

} // namespace Rogu
