#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class LootScene final : public SharedSceneHelpers
{
public:
    LootScene();
    void render() override;
};

} // namespace Rogu
