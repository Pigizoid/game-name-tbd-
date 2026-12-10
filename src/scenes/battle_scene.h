#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class BattleScene final : public SharedSceneHelpers
{
public:
    BattleScene();
    void render() override;
};

} // namespace Rogu
