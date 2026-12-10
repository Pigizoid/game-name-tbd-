#include "event_route_scene.h"

namespace Rogu {

EventRouteScene::EventRouteScene()
    : SharedSceneHelpers("CHOOSE AN EVENT", {
          {"EVENT 1", SceneId::Event},
          {"EVENT 2", SceneId::Event},
          {"EVENT 3", SceneId::Event},
          {"BACK", SceneId::Loot}})
{
}

} // namespace Rogu
