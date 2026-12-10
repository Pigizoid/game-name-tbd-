#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class BattleRouteScene final : public SharedSceneHelpers
{
public:
    BattleRouteScene();
    void render() override;
};

} // namespace Rogu
