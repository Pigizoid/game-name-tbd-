#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class GameOverScene final : public SharedSceneHelpers
{
public:
    GameOverScene();
    void render() override;
};

} // namespace Rogu
