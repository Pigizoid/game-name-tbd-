#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class UnlocksScene final : public SharedSceneHelpers
{
public:
    UnlocksScene();
    void render() override;
};

} // namespace Rogu
