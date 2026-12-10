#include "victory_scene.h"

namespace Rogu {

VictoryScene::VictoryScene()
    : SharedSceneHelpers("VICTORY", {
          {"CONTINUE ENDLESS", SceneId::Craft},
          {"MAIN MENU", SceneId::Title}})
{
}

} // namespace Rogu
