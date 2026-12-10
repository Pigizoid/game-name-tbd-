#include "character_select_scene.h"

namespace Rogu {

CharacterSelectScene::CharacterSelectScene()
    : SharedSceneHelpers("CHARACTER SELECT", {
          {"START RUN", SceneId::Craft},
          {"BACK", SceneId::Title}})
{
}

} // namespace Rogu
