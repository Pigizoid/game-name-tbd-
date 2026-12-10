#include "event_scene.h"

namespace Rogu {

EventScene::EventScene()
    : SharedSceneHelpers("EVENT", {
          {"COMPLETE EVENT", SceneId::Well},
          {"DISCOVER PET", SceneId::Well}})
{
}

} // namespace Rogu
