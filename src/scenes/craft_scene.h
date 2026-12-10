#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class CraftScene final : public SharedSceneHelpers
{
public:
    CraftScene();
    void render() override;
};

} // namespace Rogu
