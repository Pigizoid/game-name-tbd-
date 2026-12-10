#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class WellScene final : public SharedSceneHelpers
{
public:
    WellScene();
    void render() override;
};

} // namespace Rogu
