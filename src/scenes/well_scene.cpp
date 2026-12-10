#include "well_scene.h"

namespace Rogu {

WellScene::WellScene()
    : SharedSceneHelpers("WELL / BUCKET", {
          {"CONFIRM RESOURCES", SceneId::Craft}})
{
}

} // namespace Rogu
