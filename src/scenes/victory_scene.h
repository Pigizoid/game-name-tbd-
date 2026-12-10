#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class VictoryScene final : public SharedSceneHelpers
{
public:
    VictoryScene();
    void render() override;
};

} // namespace Rogu
