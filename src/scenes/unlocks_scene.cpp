#include "unlocks_scene.h"

namespace Rogu {

UnlocksScene::UnlocksScene()
    : SharedSceneHelpers("UNLOCKS", {
          {"BACK", SceneId::Title}})
{
}

} // namespace Rogu
